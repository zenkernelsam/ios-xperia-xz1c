// An independent Shadowsocks AEAD server, used to prove the Rust side's wire
// format interoperates with something that is not itself.
//
// It uses Go's standard library only, and speaks the same framing the author's
// nodes do: [salt][enc(len)+tag][enc(payload)+tag], with the subkey derived as
// HKDF-SHA1(master, salt, "ss-subkey") and the nonce incremented per record.
//
// Behaviour, so a test can assert something specific:
//   - decrypts the first record, which must start with an ATYP address
//   - replies on its own salt with "SHADOWCORE-SS-OK " followed by an echo of
//     every record it received
//
// Build and run:  go build -o /tmp/ss_server . && /tmp/ss_server <port>
package main

import (
	"bufio"
	"bytes"
	"context"
	"crypto/aes"
	"crypto/cipher"
	"crypto/ecdsa"
	"crypto/elliptic"
	"crypto/hmac"
	"crypto/md5"
	"crypto/rand"
	"crypto/sha1"
	"crypto/sha256"
	"crypto/tls"
	"crypto/x509"
	"crypto/x509/pkix"
	"encoding/binary"
	"encoding/hex"
	"encoding/pem"
	"fmt"
	"io"
	"math/big"
	"net"
	"net/http"
	"os"
	"strconv"
	"strings"
	"sync"
	"time"

	"golang.org/x/crypto/chacha20poly1305"
	// A QUIC implementation nobody wrote here: the DoQ node's peer, so the ALPN token, the stream
	// per query and the two-octet framing are judged by a second implementation of the same RFCs.
	"github.com/quic-go/quic-go"
)

// A Trojan node, for verifying the request framing the Rust side builds:
//
//	hex(SHA-224(password)) CRLF cmd ATYP addr CRLF payload
//
// It checks the credential and the command, then either echoes (so a test can
// assert the framing) or relays to the address the client named. Plain TCP:
// a real node speaks this inside TLS, and that wrap is not what is under test.
// selfSignedCert mints a certificate for the node and returns it with its DER
// form, so a client can pin exactly the certificate the server presents.
func selfSignedCert(host string) (tls.Certificate, []byte, error) {
	// Two certificates: a CA to pin, and the leaf it signs. webpki refuses a
	// certificate that is both a CA and the end entity, which one self-signed
	// certificate would be, so pinning a self-signed leaf does not work.
	caKey, err := ecdsa.GenerateKey(elliptic.P256(), rand.Reader)
	if err != nil {
		return tls.Certificate{}, nil, err
	}
	caTmpl := x509.Certificate{
		SerialNumber:          big.NewInt(1),
		Subject:               pkix.Name{CommonName: "shadowcore-interop-ca"},
		NotBefore:             time.Now().Add(-time.Hour),
		NotAfter:              time.Now().Add(24 * time.Hour),
		KeyUsage:              x509.KeyUsageCertSign | x509.KeyUsageDigitalSignature,
		BasicConstraintsValid: true,
		IsCA:                  true,
	}
	caDer, err := x509.CreateCertificate(rand.Reader, &caTmpl, &caTmpl, &caKey.PublicKey, caKey)
	if err != nil {
		return tls.Certificate{}, nil, err
	}

	leafKey, err := ecdsa.GenerateKey(elliptic.P256(), rand.Reader)
	if err != nil {
		return tls.Certificate{}, nil, err
	}
	leafTmpl := x509.Certificate{
		SerialNumber:          big.NewInt(2),
		Subject:               pkix.Name{CommonName: host},
		NotBefore:             time.Now().Add(-time.Hour),
		NotAfter:              time.Now().Add(24 * time.Hour),
		KeyUsage:              x509.KeyUsageDigitalSignature,
		ExtKeyUsage:           []x509.ExtKeyUsage{x509.ExtKeyUsageServerAuth},
		BasicConstraintsValid: true,
		IsCA:                  false,
		DNSNames:              []string{host},
	}
	leafDer, err := x509.CreateCertificate(rand.Reader, &leafTmpl, &caTmpl, &leafKey.PublicKey, caKey)
	if err != nil {
		return tls.Certificate{}, nil, err
	}
	keyDer, err := x509.MarshalECPrivateKey(leafKey)
	if err != nil {
		return tls.Certificate{}, nil, err
	}
	// The leaf first, then its issuer, so the client can build the chain to the
	// pinned anchor.
	chain := append(
		pem.EncodeToMemory(&pem.Block{Type: "CERTIFICATE", Bytes: leafDer}),
		pem.EncodeToMemory(&pem.Block{Type: "CERTIFICATE", Bytes: caDer})...,
	)
	cert, err := tls.X509KeyPair(chain, pem.EncodeToMemory(&pem.Block{Type: "EC PRIVATE KEY", Bytes: keyDer}))
	return cert, caDer, err
}

func trojanHash(password string) string {
	sum := sha256.Sum224([]byte(password))
	return hex.EncodeToString(sum[:])
}

func trojanHandle(conn net.Conn, relay bool) error {
	defer conn.Close()
	br := bufio.NewReader(conn)

	line, err := br.ReadString('\n')
	if err != nil {
		return err
	}
	credential := strings.TrimRight(line, "\r\n")
	if credential != trojanHash("shadowcore-trojan") {
		return fmt.Errorf("bad credential %q", credential)
	}
	cmd, err := br.ReadByte()
	if err != nil {
		return err
	}
	if cmd != 1 {
		return fmt.Errorf("unsupported command %d", cmd)
	}
	atyp, err := br.ReadByte()
	if err != nil {
		return err
	}
	var host string
	switch atyp {
	case 1:
		b := make([]byte, 4)
		if _, err := io.ReadFull(br, b); err != nil {
			return err
		}
		host = net.IP(b).String()
	case 3:
		l, err := br.ReadByte()
		if err != nil {
			return err
		}
		b := make([]byte, int(l))
		if _, err := io.ReadFull(br, b); err != nil {
			return err
		}
		host = string(b)
	case 4:
		b := make([]byte, 16)
		if _, err := io.ReadFull(br, b); err != nil {
			return err
		}
		host = net.IP(b).String()
	default:
		return fmt.Errorf("unexpected ATYP %d", atyp)
	}
	portBytes := make([]byte, 2)
	if _, err := io.ReadFull(br, portBytes); err != nil {
		return err
	}
	port := binary.BigEndian.Uint16(portBytes)
	if line, err := br.ReadString('\n'); err != nil || line != "\r\n" {
		return fmt.Errorf("request head is not terminated by CRLF (%q)", line)
	}
	fmt.Printf("trojan target %s:%d\n", host, port)

	if relay {
		up, err := net.Dial("tcp", net.JoinHostPort(host, strconv.Itoa(int(port))))
		if err != nil {
			fmt.Fprintf(os.Stderr, "dial %s:%d: %v\n", host, port, err)
			return nil
		}
		defer up.Close()
		fmt.Printf("relay %s:%d\n", host, port)
		done := make(chan struct{})
		go func() {
			defer close(done)
			_, _ = io.Copy(conn, up)
		}()
		// From the bufio reader, not the connection: it may already hold
		// payload that arrived with the head.
		_, _ = io.Copy(up, br)
		<-done
		return nil
	}

	if _, err := conn.Write([]byte("SHADOWCORE-TROJAN-OK")); err != nil {
		return err
	}
	_, err = io.Copy(conn, br)
	return err
}

const (
	password = "shadowcore-interop"
	keyLen   = 32
	tagLen   = 16
)

// method selects the AEAD, so the same framing is exercised over two cipher
// families: one from Go's standard library, one from x/crypto.
var method = "aes-256-gcm"

func newAEAD(key []byte) (cipher.AEAD, error) {
	switch method {
	case "aes-256-gcm", "":
		block, err := aes.NewCipher(key)
		if err != nil {
			return nil, err
		}
		return cipher.NewGCM(block)
	case "chacha20-ietf-poly1305":
		return chacha20poly1305.New(key)
	default:
		return nil, fmt.Errorf("unsupported method %q", method)
	}
}

func evpBytesToKey(pw string, n int) []byte {
	var out, prev []byte
	for len(out) < n {
		h := md5.New()
		h.Write(prev)
		h.Write([]byte(pw))
		prev = h.Sum(nil)
		out = append(out, prev...)
	}
	return out[:n]
}

func hkdfSHA1(secret, salt []byte, info string, n int) []byte {
	prk := hmac.New(sha1.New, salt)
	prk.Write(secret)
	key := prk.Sum(nil)
	var out, t []byte
	for i := byte(1); len(out) < n; i++ {
		m := hmac.New(sha1.New, key)
		m.Write(t)
		m.Write([]byte(info))
		m.Write([]byte{i})
		t = m.Sum(nil)
		out = append(out, t...)
	}
	return out[:n]
}

func incNonce(n []byte) {
	for i := range n {
		n[i]++
		if n[i] != 0 {
			return
		}
	}
}

// readRecord decrypts one length record and returns the payload record's bytes.
func readRecord(r io.Reader, g cipher.AEAD, nonce []byte) ([]byte, error) {
	lenBuf := make([]byte, 2+tagLen)
	if _, err := io.ReadFull(r, lenBuf); err != nil {
		return nil, err
	}
	plain, err := g.Open(lenBuf[:0], nonce, lenBuf, nil)
	if err != nil {
		return nil, fmt.Errorf("length record: %w", err)
	}
	incNonce(nonce)
	n := int(binary.BigEndian.Uint16(plain))
	if n == 0 {
		return nil, io.EOF
	}
	pay := make([]byte, n+tagLen)
	if _, err := io.ReadFull(r, pay); err != nil {
		return nil, err
	}
	out, err := g.Open(pay[:0], nonce, pay, nil)
	if err != nil {
		return nil, fmt.Errorf("payload record: %w", err)
	}
	incNonce(nonce)
	return out, nil
}

func writeRecord(w io.Writer, g cipher.AEAD, nonce []byte, payload []byte) error {
	out := make([]byte, 0, 2+tagLen+len(payload)+tagLen)
	out = g.Seal(out, nonce, []byte{byte(len(payload) >> 8), byte(len(payload))}, nil)
	incNonce(nonce)
	out = g.Seal(out, nonce, payload, nil)
	incNonce(nonce)
	_, err := w.Write(out)
	return err
}

// relayTo dials the requested target and pipes the stream through it, so the
// client's HTTP hop (or anything else) is carried end to end. Half-close is
// honoured in both directions: a clean client end closes the target's write
// side and lets the reply finish.
//
// `originOverride`, when set, replaces the requested address but not the log line
// that names it. The benchmark needs that: the kernel reaches this node with a
// **name** (it turned the fake address back into one) and a name only exists in the
// tunnel's world, so dialling it would need DNS that no test has - while the
// request's own name is exactly the evidence worth keeping.
func relayTo(conn net.Conn, initial []byte, host string, port uint16, rAEAD, wAEAD cipher.AEAD, rNonce, wNonce []byte) error {
	target := net.JoinHostPort(host, strconv.Itoa(int(port)))
	if originOverride != "" {
		fmt.Printf("asked for %s:%d, dialling %s instead\n", host, port, originOverride)
		target = originOverride
	}
	up, err := net.Dial("tcp", target)
	if err != nil {
		fmt.Fprintf(os.Stderr, "dial %s: %v\n", target, err)
		return nil
	}
	defer up.Close()
	fmt.Printf("relay %s:%d\n", host, port)
	if len(initial) > 0 {
		if _, err := up.Write(initial); err != nil {
			return err
		}
	}

	done := make(chan struct{})
	go func() {
		defer close(done)
		buf := make([]byte, 16*1024)
		for {
			n, err := up.Read(buf)
			if n > 0 {
				if werr := writeRecord(conn, wAEAD, wNonce, buf[:n]); werr != nil {
					return
				}
			}
			if err != nil {
				return
			}
		}
	}()

	for {
		payload, err := readRecord(conn, rAEAD, rNonce)
		if err == io.EOF {
			if tc, ok := up.(*net.TCPConn); ok {
				tc.CloseWrite()
			}
			break
		}
		if err != nil {
			return err
		}
		if _, err := up.Write(payload); err != nil {
			return err
		}
	}
	<-done
	return nil
}

func handle(conn net.Conn, master []byte, relay bool) error {
	defer conn.Close()

	salt := make([]byte, keyLen)
	if _, err := io.ReadFull(conn, salt); err != nil {
		return fmt.Errorf("client salt: %w", err)
	}
	rAEAD, err := newAEAD(hkdfSHA1(master, salt, "ss-subkey", keyLen))
	if err != nil {
		return err
	}
	rNonce := make([]byte, rAEAD.NonceSize())

	// The server's direction gets its own salt, as the protocol requires.
	outSalt := make([]byte, keyLen)
	if _, err := rand.Read(outSalt); err != nil {
		return err
	}
	wAEAD, err := newAEAD(hkdfSHA1(master, outSalt, "ss-subkey", keyLen))
	if err != nil {
		return err
	}
	wNonce := make([]byte, wAEAD.NonceSize())
	if _, err := conn.Write(outSalt); err != nil {
		return err
	}

	first := true
	for {
		payload, err := readRecord(conn, rAEAD, rNonce)
		if err == io.EOF {
			return nil
		}
		if err != nil {
			return err
		}
		if first {
			// ATYP + address + port; the test sends example.com:443.
			atyp := payload[0]
			var host string
			var off int
			switch atyp {
			case 1:
				host = net.IP(payload[1:5]).String()
				off = 5
			case 3:
				l := int(payload[1])
				host = string(payload[2 : 2+l])
				off = 2 + l
			case 4:
				host = net.IP(payload[1:17]).String()
				off = 17
			default:
				return fmt.Errorf("unexpected ATYP %d", atyp)
			}
			port := binary.BigEndian.Uint16(payload[off : off+2])
			fmt.Printf("target %s:%d\n", host, port)
			if relay {
				return relayTo(conn, payload[off+2:], host, port, rAEAD, wAEAD, rNonce, wNonce)
			}
			// Acknowledge with a fixed banner, then echo each record back.
			if err := writeRecord(conn, wAEAD, wNonce, []byte("SHADOWCORE-SS-OK")); err != nil {
				return err
			}
			first = false
			if len(payload) > off+2 {
				if err := writeRecord(conn, wAEAD, wNonce, payload[off+2:]); err != nil {
					return err
				}
			}
			continue
		}
		if err := writeRecord(conn, wAEAD, wNonce, payload); err != nil {
			return err
		}
		fmt.Printf("echoed %d bytes\n", len(payload))
	}
}

// originOverride is the `-origin` flag: a fixed address for relay mode, so a
// benchmark's origin does not have to be resolvable from inside a tunnel.
var originOverride string

func main() {
	relay := false
	trojan := false
	dns := false
	h2 := false
	doq := false
	tlsCertPath := ""
	args := os.Args[1:]
	for len(args) > 0 && len(args[0]) > 1 && args[0][0] == '-' {
		switch args[0] {
		case "-tls-cert":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-tls-cert needs a path")
				os.Exit(2)
			}
			tlsCertPath = args[1]
			args = args[1:]
		case "-trojan":
			trojan = true
		case "-dns":
			dns = true
		case "-doq":
			// DNS over QUIC (RFC 9250) instead of the UDP/TCP listener, so the peer is a QUIC stack
			// nobody here wrote (quic-go) and the framing is judged by it.
			doq = true
		case "-h2":
			h2 = true
		case "-relay":
			relay = true
		case "-origin":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-origin needs host:port")
				os.Exit(2)
			}
			originOverride = args[1]
			args = args[1:]
		case "-method":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-method needs a value")
				os.Exit(2)
			}
			method = args[1]
			args = args[1:]
		default:
			fmt.Fprintf(os.Stderr, "unknown flag %s\n", args[0])
			os.Exit(2)
		}
		args = args[1:]
	}
	if len(args) != 1 {
		fmt.Fprintln(os.Stderr, "usage: ss_server [-relay] [-origin host:port] [-method <name>] [-trojan] [-dns|-doq|-h2] <port>")
		os.Exit(2)
	}
	// The same DNS answers as the UDP/TCP node, but reached over QUIC: the peer for the Rust side's
	// RFC 9250 client is quic-go, which is a different implementation of both QUIC and the framing.
	if doq {
		if err := serveDoQ(args[0], tlsCertPath); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	// A real HTTP/2 server, which is what says the Rust side's frames and HPACK interoperate with
	// something that is not itself. Go's standard library turns HTTP/2 on for a TLS listener by itself,
	// so this is an independent implementation of the same RFCs rather than a mock.
	if h2 {
		if err := serveDoH2(args[0], tlsCertPath); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	// A DNS node stands in for an upstream resolver. It serves the same port over UDP
	// and TCP, which is what a real resolver does and what lets a caller's readiness
	// check be a connection rather than a guess.
	if dns {
		if err := serveDNS(args[0], tlsCertPath); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	ln, err := net.Listen("tcp", "127.0.0.1:"+args[0])
	if err != nil {
		fmt.Fprintln(os.Stderr, err)
		os.Exit(1)
	}
	// The port is printed so a caller using port 0 can discover it.
	kind := "shadowsocks method " + method
	if trojan {
		kind = "trojan"
	}
	if tlsCertPath != "" {
		host := "shadowcore.test"
		cert, der, err := selfSignedCert(host)
		if err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		if err := os.WriteFile(tlsCertPath, der, 0o600); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		ln = tls.NewListener(ln, &tls.Config{Certificates: []tls.Certificate{cert}})
		kind += " over TLS (cert " + host + ")"
	}
	fmt.Printf("listening %s %s\n", ln.Addr().String(), kind)
	master := evpBytesToKey(password, keyLen)
	for {
		conn, err := ln.Accept()
		if err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		go func() {
			var err error
			if trojan {
				err = trojanHandle(conn, relay)
			} else {
				err = handle(conn, master, relay)
			}
			if err != nil {
				fmt.Fprintf(os.Stderr, "connection: %v\n", err)
			}
		}()
	}
}

// The address this node answers with. TEST-NET-3 is reserved for documentation, so
// no real host is being pointed at.
const dnsTestAddress = "203.0.113.9"

// serveDNS answers every A query with one fixed address, written out by hand.
//
// It deliberately shares no code with the kernel's DNS codec: a pass then means the
// wire format matched a second implementation, which is the only kind of check that
// can tell a shared misunderstanding from a correct one.
// serveDoQ answers DNS over QUIC (RFC 9250), and its shape is the RFC's: a query and its answer on a
// **client-initiated bidirectional stream of their own**, each carrying the same two-octet length
// prefix the TCP framing uses (§4.2), with the client's FIN ending the query and the server's ending
// the response. One connection carries as many streams as the client opens, which is what the
// connection-reuse case is and what the Rust side's test counts.
//
// The peer is quic-go rather than anything written here, and the answers come from `dnsAnswer`, the
// same function the UDP/TCP node answers with - so a pass says the QUIC layer and the framing were
// understood by a second implementation, while the DNS message itself is the one that node has
// already been judged on.
func serveDoQ(port string, tlsCert string) error {
	host := "shadowcore.test"
	cert, der, err := selfSignedCert(host)
	if err != nil {
		return err
	}
	if tlsCert != "" {
		if err := os.WriteFile(tlsCert, der, 0o600); err != nil {
			return err
		}
	}
	tlsConfig := &tls.Config{
		Certificates: []tls.Certificate{cert},
		// ECH never applies here: this node has no ECH keys, so a client that offered ECH would see
		// its inner hello refused rather than decrypted.
		NextProtos: []string{"doq"},
	}
	quicConfig := &quic.Config{}

	addr, err := net.ResolveUDPAddr("udp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	ln, err := quic.ListenAddr(addr.String(), tlsConfig, quicConfig)
	if err != nil {
		return err
	}
	defer ln.Close()

	connections := 0
	streams := 0
	// The readiness line the harness waits for: a QUIC listener is UDP, so the shell's TCP port check
	// cannot see it, and saying so out loud beats a sleep that guesses.
	fmt.Printf("doq listening %s (cert %s, answering %s)\n", ln.Addr().String(), host, dnsTestAddress)

	for {
		conn, err := ln.Accept(context.Background())
		if err != nil {
			return err
		}
		connections++
		fmt.Printf("doq: connection %d opened (alpn %s)\n", connections, conn.ConnectionState().TLS.NegotiatedProtocol)
		go func(conn *quic.Conn) {
			for {
				stream, err := conn.AcceptStream(context.Background())
				if err != nil {
					return
				}
				streams++
				go func(stream *quic.Stream) {
					defer stream.Close()
					var lenBuf [2]byte
					if _, err := io.ReadFull(stream, lenBuf[:]); err != nil {
						return
					}
					query := make([]byte, int(lenBuf[0])<<8|int(lenBuf[1]))
					if _, err := io.ReadFull(stream, query); err != nil {
						return
					}
					reply := dnsAnswer(query)
					if reply == nil {
						return
					}
					fmt.Printf("doq: stream %d asked %d bytes, answering %d\n", streams, len(query), len(reply))
					framed := make([]byte, 2, 2+len(reply))
					framed[0] = byte(len(reply) >> 8)
					framed[1] = byte(len(reply))
					framed = append(framed, reply...)
					_, _ = stream.Write(framed)
					// §4.2: the FIN says the response is complete, so a client reads to the end of the
					// stream rather than to a byte count.
					_ = stream.Close()
				}(stream)
			}
		}(conn)
	}
}

func serveDNS(port string, tlsCert string) error {
	udpAddr, err := net.ResolveUDPAddr("udp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	udp, err := net.ListenUDP("udp", udpAddr)
	if err != nil {
		return err
	}
	ln, err := net.Listen("tcp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	// The same port also serves DNS over TLS when a certificate is asked for: the stream framing
	// below, inside a handshake. The DER is written out so a client can pin exactly the
	// certificate this server presents, which is the policy the Rust side uses everywhere.
	kind := "udp and tcp"
	if tlsCert != "" {
		host := "shadowcore.test"
		cert, der, err := selfSignedCert(host)
		if err != nil {
			return err
		}
		if err := os.WriteFile(tlsCert, der, 0o600); err != nil {
			return err
		}
		ln = tls.NewListener(ln, &tls.Config{Certificates: []tls.Certificate{cert}})
		kind = "udp, tcp and dot (cert " + host + ")"
	}
	fmt.Printf("listening %s dns (%s, answering %s)\n", udp.LocalAddr().String(), kind, dnsTestAddress)

	go func() {
		buf := make([]byte, 1500)
		for {
			n, from, err := udp.ReadFromUDP(buf)
			if err != nil {
				return
			}
			if reply := dnsAnswer(buf[:n]); reply != nil {
				_, _ = udp.WriteToUDP(reply, from)
			}
		}
	}()

	for {
		conn, err := ln.Accept()
		if err != nil {
			return err
		}
		go func(conn net.Conn) {
			defer conn.Close()
			// One port, two protocols, told apart by what arrives first. DNS over TLS prefixes its
			// message with a two-byte length; DoH begins with a request line. A real DNS message is
			// small, so a first pair of bytes that could not be a length is an HTTP request - and
			// the two bytes are handed on rather than dropped, since they are its first two.
			var first [2]byte
			if _, err := io.ReadFull(conn, first[:]); err != nil {
				return
			}
			want := int(first[0])<<8 | int(first[1])
			if want > 4096 {
				dohAnswer(conn, first[:])
				return
			}
			query := make([]byte, want)
			if _, err := io.ReadFull(conn, query); err != nil {
				return
			}
			reply := dnsAnswer(query)
			if reply == nil {
				return
			}
			out := append([]byte{byte(len(reply) >> 8), byte(len(reply))}, reply...)
			_, _ = conn.Write(out)
		}(conn)
	}
}

// readHTTPHead reads until the empty line that ends a header block, starting with the bytes the
// caller already read to tell this protocol from the one that shares the port.
func readHTTPHead(conn net.Conn, prefix []byte) (string, error) {
	head := append([]byte{}, prefix...)
	one := make([]byte, 1)
	for len(head) < 16*1024 {
		if _, err := io.ReadFull(conn, one); err != nil {
			return "", err
		}
		head = append(head, one[0])
		if bytes.HasSuffix(head, []byte("\r\n\r\n")) {
			return string(head), nil
		}
	}
	return "", fmt.Errorf("the headers never ended")
}

// dohAnswer serves one DoH request: it reads the request, checks what RFC 8484 requires of it, and
// answers with the DNS message as the body.
//
// The checks are the point of this function. A client that sends the right bytes because the test
// told it to is not evidence; a client whose request a second implementation accepts is. So the node
// refuses anything that is not a POST to /dns-query with both media types named, and - because
// RFC 8484 4.1.1 asks for it - refuses a request whose DNS ID is not 0.
func dohAnswer(conn net.Conn, prefix []byte) {
	head, err := readHTTPHead(conn, prefix)
	if err != nil {
		fmt.Printf("doh: %v\n", err)
		return
	}
	lines := strings.Split(head, "\r\n")
	if len(lines) == 0 || !strings.HasPrefix(lines[0], "POST /dns-query ") {
		fmt.Printf("doh: refused a request line %q\n", lines[0])
		return
	}
	length, accept, ctype := -1, "", ""
	for _, line := range lines[1:] {
		name, value, ok := strings.Cut(line, ":")
		if !ok {
			continue
		}
		switch strings.ToLower(strings.TrimSpace(name)) {
		case "content-length":
			length, _ = strconv.Atoi(strings.TrimSpace(value))
		case "accept":
			accept = strings.TrimSpace(value)
		case "content-type":
			ctype = strings.TrimSpace(value)
		}
	}
	if length < 0 || accept != "application/dns-message" || ctype != "application/dns-message" {
		fmt.Printf("doh: refused a request (content-length %d, accept %q, content-type %q)\n", length, accept, ctype)
		return
	}
	body := make([]byte, length)
	if _, err := io.ReadFull(conn, body); err != nil {
		fmt.Printf("doh: the body was short: %v\n", err)
		return
	}
	if len(body) < 2 || body[0] != 0 || body[1] != 0 {
		fmt.Printf("doh: refused a request whose DNS id was not 0 (% x)\n", body[:2])
		return
	}
	reply := dnsAnswer(body)
	if reply == nil {
		return
	}
	fmt.Printf("doh: answered a %d-byte POST to /dns-query with id 0, %d bytes back\n", len(body), len(reply))
	header := fmt.Sprintf("HTTP/1.1 200 OK\r\ncontent-type: application/dns-message\r\ncontent-length: %d\r\n\r\n", len(reply))
	_, _ = conn.Write(append([]byte(header), reply...))
}

// serveDoH2 serves DoH over HTTP/2 on its own port, and counts the connections it is served over.
//
// That count is the point. RFC 8484 §5.2 argues for HTTP/2 because many queries can share one
// connection - parallelism and header compression - so "three queries over one connection" is the
// claim to check, and a server that counts its own connections is the thing that can check it.
//
// The request is checked the way the HTTP/1.1 side checks it: a POST to /dns-query, both media types
// named, and a DNS ID of 0 (RFC 8484 §4.1.1). In HTTP/2 the authority arrives as `:authority`, which
// Go puts in `r.Host`.
func serveDoH2(port string, tlsCertPath string) error {
	host := "shadowcore.test"
	cert, der, err := selfSignedCert(host)
	if err != nil {
		return err
	}
	if tlsCertPath != "" {
		if err := os.WriteFile(tlsCertPath, der, 0o600); err != nil {
			return err
		}
	}

	var mutex sync.Mutex
	connections, served := 0, 0
	handler := http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		body, err := io.ReadAll(r.Body)
		if err != nil {
			w.WriteHeader(http.StatusBadRequest)
			return
		}
		if r.Method != http.MethodPost || r.URL.Path != "/dns-query" ||
			r.Header.Get("content-type") != "application/dns-message" ||
			r.Header.Get("accept") != "application/dns-message" ||
			r.Host != host {
			fmt.Printf("doh-h2: refused %s %s (content-type %q, accept %q, authority %q)\n",
				r.Method, r.URL.Path, r.Header.Get("content-type"), r.Header.Get("accept"), r.Host)
			w.WriteHeader(http.StatusBadRequest)
			return
		}
		if len(body) < 2 || body[0] != 0 || body[1] != 0 {
			fmt.Printf("doh-h2: refused a request whose DNS id was not 0 (% x)\n", body[:2])
			w.WriteHeader(http.StatusBadRequest)
			return
		}
		reply := dnsAnswer(body)
		if reply == nil {
			w.WriteHeader(http.StatusBadRequest)
			return
		}
		mutex.Lock()
		served++
		seq := served
		mutex.Unlock()
		fmt.Printf("doh-h2: served request %d on %s: a %d-byte POST to /dns-query with id 0, %d bytes back (proto %s)\n",
			seq, r.RemoteAddr, len(body), len(reply), r.Proto)
		w.Header().Set("content-type", "application/dns-message")
		_, _ = w.Write(reply)
	})

	server := &http.Server{
		Handler: handler,
		// The protocol is named explicitly so a client that offers h2 gets it and a client that offers
		// anything else is told so by the handshake rather than by a frame it cannot read.
		TLSConfig: &tls.Config{Certificates: []tls.Certificate{cert}, NextProtos: []string{"h2"}},
		ConnState: func(_ net.Conn, state http.ConnState) {
			if state != http.StateNew {
				return
			}
			mutex.Lock()
			connections++
			n := connections
			mutex.Unlock()
			fmt.Printf("doh-h2: connection %d opened\n", n)
		},
	}
	listener, err := net.Listen("tcp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	fmt.Printf("listening %s doh over http/2 (cert %s)\n", listener.Addr().String(), host)
	return server.ServeTLS(listener, "", "")
}

// dnsTestECH is what the node publishes in its HTTPS record: an ECHConfigList, which is what an
// `ech` SvcParam carries. The bytes are made up and are not a config any TLS stack would accept -
// that is deliberate. The question here is whether the bytes cross the wire and are read out by
// the RFC 9460 layout, and a made-up value answers it, while a real one would only add a reason for
// the test to depend on something else. The Rust side pins the same bytes.
var dnsTestECH = []byte{
	0x00, 0x0E, 0xFE, 0x0D, 0x00, 0x0A, 'S', 'H', 'A', 'D', 'O', 'W', 'C', 'O', 'R', 'E',
}

// dnsHTTPSAnswer answers an HTTPS query with one HTTPS record: priority, the root target, then
// `alpn` (key 1) and `ech` (key 5) as key/length/value in increasing key order, per RFC 9460 §2.2.
// Hand-written, so the Rust reader is checking the layout against a second implementation of it
// rather than against itself.
func dnsHTTPSAnswer(query []byte, qend int) []byte {
	params := []byte{
		0x00, 0x01, 0x00, 0x03, 0x02, 'h', '2', // alpn = ["h2"]
	}
	params = append(params, 0x00, 0x05, 0x00, byte(len(dnsTestECH))) // ech
	params = append(params, dnsTestECH...)
	rdata := append([]byte{0x00, 0x01, 0x00}, params...) // priority 1, target root

	reply := make([]byte, 0, qend+len(rdata)+16)
	reply = append(reply, query[0], query[1]) // the id
	reply = append(reply, 0x81, 0x80)         // QR, RD echoed, RA
	reply = append(reply, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00)
	reply = append(reply, query[12:qend]...)      // the question, unchanged
	reply = append(reply, 0xC0, 0x0C)             // the answer's name points at it
	reply = append(reply, 0x00, 0x41, 0x00, 0x01) // HTTPS, IN
	reply = append(reply, 0x00, 0x00, 0x00, 0x3C) // a TTL of sixty seconds
	reply = append(reply, byte(len(rdata)>>8), byte(len(rdata)))
	reply = append(reply, rdata...)
	fmt.Printf("dns: answered a %d-byte query with an HTTPS record of %d bytes\n", len(query), len(reply))
	return reply
}

// dnsAnswer echoes the query's id and its question verbatim, then appends one A
// record whose name is a compression pointer at that question - which is what a
// resolver does and what a parser has to be able to walk.
func dnsAnswer(query []byte) []byte {
	if len(query) < 13 {
		return nil
	}
	at := 12
	for at < len(query) && query[at] != 0 {
		if at+int(query[at])+1 > len(query) {
			return nil
		}
		at += int(query[at]) + 1
	}
	// The terminating zero, then QTYPE and QCLASS.
	if at+5 > len(query) {
		return nil
	}
	qend := at + 5
	// The type asked for decides what comes back: an HTTPS query gets the record that carries
	// the ECH config, everything else gets the address the rest of the suite is about.
	qtype := int(query[at+1])<<8 | int(query[at+2])
	if qtype == 65 {
		return dnsHTTPSAnswer(query, qend)
	}
	reply := make([]byte, 0, qend+16)
	reply = append(reply, query[0], query[1]) // the id
	reply = append(reply, 0x81, 0x80)         // QR, RD echoed, RA
	reply = append(reply, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00)
	reply = append(reply, query[12:qend]...) // the question, unchanged
	reply = append(reply, 0xC0, 0x0C)        // the answer's name points at it
	reply = append(reply, 0x00, 0x01, 0x00, 0x01)
	reply = append(reply, 0x00, 0x00, 0x00, 0x3C) // a TTL of sixty seconds
	reply = append(reply, 0x00, 0x04)
	reply = append(reply, net.ParseIP(dnsTestAddress).To4()...)
	fmt.Printf("dns: answered a %d-byte query with %d bytes\n", len(query), len(reply))
	return reply
}
