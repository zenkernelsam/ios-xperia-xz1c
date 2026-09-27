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
	"encoding/base64"
	"encoding/binary"
	"encoding/hex"
	"encoding/pem"
	"fmt"
	"hash/crc32"
	"io"
	"math/big"
	"net"
	"net/http"
	"os"
	"strconv"
	"strings"
	"sync"
	"time"

	"golang.org/x/crypto/argon2"
	"golang.org/x/crypto/blake2b"
	"golang.org/x/crypto/chacha20poly1305"
	"golang.org/x/crypto/ed25519"
	"golang.org/x/crypto/ssh"
	"golang.org/x/net/http2"

	"context"
	"net/netip"

	apis "github.com/SUDOKU-ASCII/sudoku/apis"
	"github.com/SUDOKU-ASCII/sudoku/pkg/connutil"
	sudokuobfs "github.com/SUDOKU-ASCII/sudoku/pkg/obfs/sudoku"
	awgconn "github.com/amnezia-vpn/amneziawg-go/conn"
	awgdevice "github.com/amnezia-vpn/amneziawg-go/device"
	awgnetstack "github.com/amnezia-vpn/amneziawg-go/tun/netstack"
	"github.com/quic-go/quic-go"
	"github.com/quic-go/quic-go/http3"
	"github.com/quic-go/quic-go/quicvarint"
	"golang.zx2c4.com/wireguard/conn"
	"golang.zx2c4.com/wireguard/device"
	"golang.zx2c4.com/wireguard/tun/netstack"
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

// bufConn reads buffered bytes (a handshake's leftover) before the socket.
type bufConn struct {
	net.Conn
	r io.Reader
}

func (c *bufConn) Read(p []byte) (int, error) { return c.r.Read(p) }

// wsConn is the server side of the RFC 6455 layer: Read deframes the
// client's masked frames (auto-ponging pings, close → EOF), Write emits one
// unmasked binary frame per call — the mirror image of the client's
// websocketBinaryFrame path.
type wsConn struct {
	net.Conn
	br   *bufio.Reader
	frag []byte
}

func wsReadFrame(br *bufio.Reader) (byte, []byte, error) {
	var hdr [2]byte
	if _, err := io.ReadFull(br, hdr[:]); err != nil {
		return 0, nil, err
	}
	op := hdr[0] & 0x0F
	masked := hdr[1]&0x80 != 0
	ln := uint64(hdr[1] & 0x7F)
	switch ln {
	case 126:
		var ext [2]byte
		if _, err := io.ReadFull(br, ext[:]); err != nil {
			return 0, nil, err
		}
		ln = uint64(binary.BigEndian.Uint16(ext[:]))
	case 127:
		var ext [8]byte
		if _, err := io.ReadFull(br, ext[:]); err != nil {
			return 0, nil, err
		}
		ln = binary.BigEndian.Uint64(ext[:])
	}
	var mask [4]byte
	if masked {
		if _, err := io.ReadFull(br, mask[:]); err != nil {
			return 0, nil, err
		}
	}
	payload := make([]byte, ln)
	if _, err := io.ReadFull(br, payload); err != nil {
		return 0, nil, err
	}
	if masked {
		for i := range payload {
			payload[i] ^= mask[i&3]
		}
	}
	return op, payload, nil
}

func wsWriteFrame(w io.Writer, op byte, payload []byte) error {
	hdr := []byte{0x80 | op}
	switch n := len(payload); {
	case n <= 125:
		hdr = append(hdr, byte(n))
	case n <= 0xFFFF:
		hdr = append(hdr, 126, byte(n>>8), byte(n))
	default:
		hdr = append(hdr, 127)
		var ext [8]byte
		binary.BigEndian.PutUint64(ext[:], uint64(n))
		hdr = append(hdr, ext[:]...)
	}
	if _, err := w.Write(hdr); err != nil {
		return err
	}
	_, err := w.Write(payload)
	return err
}

func (c *wsConn) Read(p []byte) (int, error) {
	for len(c.frag) == 0 {
		op, payload, err := wsReadFrame(c.br)
		if err != nil {
			return 0, err
		}
		switch op {
		case 8:
			return 0, io.EOF
		case 9:
			if err := wsWriteFrame(c.Conn, 10, nil); err != nil {
				return 0, err
			}
		case 0, 1, 2:
			c.frag = payload
		}
	}
	n := copy(p, c.frag)
	c.frag = c.frag[n:]
	return n, nil
}

func (c *wsConn) Write(p []byte) (int, error) {
	return len(p), wsWriteFrame(c.Conn, 2, p)
}

// httpUpgradeServe consumes the fake HTTP upgrade prefix and answers 200 —
// the httpupgrade obfs path, where raw protocol bytes follow the response.
func httpUpgradeServe(conn net.Conn) (*bufio.Reader, error) {
	br := bufio.NewReader(conn)
	for {
		line, err := br.ReadString('\n')
		if err != nil {
			return nil, fmt.Errorf("obfs request: %w", err)
		}
		if line == "\r\n" || line == "\n" {
			break
		}
	}
	_, err := conn.Write([]byte("HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n"))
	return br, err
}

// wsUpgradeServe consumes the WebSocket upgrade request and answers 101.
func wsUpgradeServe(conn net.Conn) (*bufio.Reader, error) {
	br := bufio.NewReader(conn)
	for {
		line, err := br.ReadString('\n')
		if err != nil {
			return nil, fmt.Errorf("ws request: %w", err)
		}
		if line == "\r\n" || line == "\n" {
			break
		}
	}
	_, err := conn.Write([]byte("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n\r\n"))
	return br, err
}

// httpObfsServe consumes the obfs GET request's headers and returns the
// reader positioned at the request body — which is stream data, not
// something to bound by Content-Length (the disguise ignores it after the
// header terminator, the same rule the client's strip side applies).
func httpObfsServe(conn net.Conn) (*bufio.Reader, error) {
	br := bufio.NewReader(conn)
	first := true
	for {
		line, err := br.ReadString('\n')
		if err != nil {
			return nil, fmt.Errorf("obfs http request: %w", err)
		}
		if first {
			fmt.Printf("obfs http request: %s", line)
			first = false
		}
		if line == "\r\n" || line == "\n" {
			break
		}
	}
	return br, nil
}

// prefixConn injects `prefix` ahead of the first Write — the fake HTTP
// response the obfs server prepends to its first upstream bytes. Later
// writes pass through untouched.
type prefixConn struct {
	net.Conn
	prefix []byte
	sent   bool
}

func (c *prefixConn) Write(p []byte) (int, error) {
	if !c.sent {
		c.sent = true
		if _, err := c.Conn.Write(c.prefix); err != nil {
			return 0, err
		}
	}
	return c.Conn.Write(p)
}

// tlsObfsServe answers the disguise's fake ClientHello: the first
// ciphertext rides inside the session_ticket extension, the random host
// in server_name, and the server replies with the 91-byte ServerHello the
// client's reader skips before de-framing records.
func tlsObfsServe(conn net.Conn) (net.Conn, error) {
	br := bufio.NewReader(conn)
	hdr := make([]byte, 5)
	if _, err := io.ReadFull(br, hdr); err != nil {
		return nil, fmt.Errorf("tls-obfs record head: %w", err)
	}
	if hdr[0] != 0x16 || hdr[1] != 0x03 {
		return nil, fmt.Errorf("tls-obfs: not a handshake record %x", hdr[:3])
	}
	body := make([]byte, int(hdr[3])<<8|int(hdr[4]))
	if _, err := io.ReadFull(br, body); err != nil {
		return nil, fmt.Errorf("tls-obfs hello: %w", err)
	}
	if len(body) < 40 || body[0] != 0x01 {
		return nil, fmt.Errorf("tls-obfs: not a ClientHello")
	}
	// version(2) random(32) sesslen(1) sessid | cipherlen(2) ciphers |
	// complen(1) comps | extlen(2) | extensions — the standard walk.
	p := 4 + 2 + 32
	if p >= len(body) {
		return nil, fmt.Errorf("tls-obfs: short hello")
	}
	sess := int(body[p])
	p += 1 + sess
	if p+2 > len(body) {
		return nil, fmt.Errorf("tls-obfs: short cipher list")
	}
	p += 2 + int(binary.BigEndian.Uint16(body[p:]))
	if p >= len(body) {
		return nil, fmt.Errorf("tls-obfs: short compression list")
	}
	p += 1 + int(body[p])
	if p+2 > len(body) {
		return nil, fmt.Errorf("tls-obfs: no extensions")
	}
	end := p + 2 + int(binary.BigEndian.Uint16(body[p:]))
	p += 2
	var head, host []byte
	for p+4 <= len(body) && p+4 <= end {
		et := binary.BigEndian.Uint16(body[p:])
		el := int(binary.BigEndian.Uint16(body[p+2:]))
		if p+4+el > len(body) {
			return nil, fmt.Errorf("tls-obfs: extension overruns the hello")
		}
		data := body[p+4 : p+4+el]
		switch et {
		case 0x23: // session_ticket carries the first ciphertext.
			head = append([]byte(nil), data...)
		case 0x00: // server_name carries the random host.
			if el >= 5 {
				nl := int(binary.BigEndian.Uint16(data[3:5]))
				if 5+nl <= el {
					host = data[5 : 5+nl]
				}
			}
		}
		p += 4 + el
	}
	fmt.Printf("tls-obfs hello: sni=%s embedded=%dB\n", string(host), len(head))

	// The disguise's ServerHello: a 91-byte record the client consumes as
	// one blob regardless of the declared length.
	hello := make([]byte, 5+91)
	copy(hello, []byte{0x16, 0x03, 0x03, 0x00, 0x5B})
	hello[5] = 0x02 // ServerHello
	if _, err := rand.Read(hello[6:]); err != nil {
		return nil, err
	}
	if _, err := conn.Write(hello); err != nil {
		return nil, err
	}
	return &tlsObfsConn{Conn: conn, br: br, head: head}, nil
}

// tlsObfsConn is the server side of the record disguise: the ticket
// payload is yielded first, then `17 03 03` records are de-framed; writes
// are framed the same way, capped at 0x4000 like the client's.
type tlsObfsConn struct {
	net.Conn
	br   *bufio.Reader
	head []byte
	buf  []byte
}

func (c *tlsObfsConn) Read(p []byte) (int, error) {
	if len(c.head) > 0 {
		n := copy(p, c.head)
		c.head = c.head[n:]
		return n, nil
	}
	for len(c.buf) == 0 {
		hdr := make([]byte, 5)
		if _, err := io.ReadFull(c.br, hdr); err != nil {
			return 0, err
		}
		if hdr[0] != 0x17 && hdr[0] != 0x16 {
			return 0, fmt.Errorf("tls-obfs: bad record type %d", hdr[0])
		}
		rec := make([]byte, int(hdr[3])<<8|int(hdr[4]))
		if _, err := io.ReadFull(c.br, rec); err != nil {
			return 0, err
		}
		c.buf = rec
	}
	n := copy(p, c.buf)
	c.buf = c.buf[n:]
	return n, nil
}

func (c *tlsObfsConn) Write(p []byte) (int, error) {
	n := 0
	for n < len(p) {
		l := len(p) - n
		if l > 0x4000 {
			l = 0x4000
		}
		rec := make([]byte, 5+l)
		copy(rec, []byte{0x17, 0x03, 0x03, byte(l >> 8), byte(l)})
		copy(rec[5:], p[n:n+l])
		if _, err := c.Conn.Write(rec); err != nil {
			return n, err
		}
		n += l
	}
	return n, nil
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
	_, host, port, err := trojanReadAddr(br)
	if err != nil {
		return err
	}
	if line, err := br.ReadString('\n'); err != nil || line != "\r\n" {
		return fmt.Errorf("request head is not terminated by CRLF (%q)", line)
	}
	fmt.Printf("trojan target %s:%d\n", host, port)

	if cmd == 3 {
		return trojanUDP(conn, br)
	}
	if cmd != 1 {
		return fmt.Errorf("unsupported command %d", cmd)
	}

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
		// The client finished sending; tell the origin, or a peer that waits
		// for EOF before answering would wait forever.
		if tc, ok := up.(*net.TCPConn); ok {
			_ = tc.CloseWrite()
		}
		<-done
		return nil
	}

	if _, err := conn.Write([]byte("SHADOWCORE-TROJAN-OK")); err != nil {
		return err
	}
	_, err = io.Copy(conn, br)
	return err
}

// trojanReadAddr parses `ATYP addr port`, the SOCKS5-style address the
// request head and every UDP packet carry.
func trojanReadAddr(br *bufio.Reader) (byte, string, int, error) {
	atyp, err := br.ReadByte()
	if err != nil {
		return 0, "", 0, err
	}
	var host string
	switch atyp {
	case 1:
		b := make([]byte, 4)
		if _, err := io.ReadFull(br, b); err != nil {
			return 0, "", 0, err
		}
		host = net.IP(b).String()
	case 3:
		l, err := br.ReadByte()
		if err != nil {
			return 0, "", 0, err
		}
		b := make([]byte, int(l))
		if _, err := io.ReadFull(br, b); err != nil {
			return 0, "", 0, err
		}
		host = string(b)
	case 4:
		b := make([]byte, 16)
		if _, err := io.ReadFull(br, b); err != nil {
			return 0, "", 0, err
		}
		host = net.IP(b).String()
	default:
		return 0, "", 0, fmt.Errorf("unexpected ATYP %d", atyp)
	}
	portBytes := make([]byte, 2)
	if _, err := io.ReadFull(br, portBytes); err != nil {
		return 0, "", 0, err
	}
	return atyp, host, int(binary.BigEndian.Uint16(portBytes)), nil
}

// trojanReadPacket reads one framed datagram: `ATYP addr port len(2) CRLF
// payload`. The frame's address is where the payload is routed.
func trojanReadPacket(br *bufio.Reader) (byte, string, int, []byte, error) {
	atyp, host, port, err := trojanReadAddr(br)
	if err != nil {
		return 0, "", 0, nil, err
	}
	var head [4]byte
	if _, err := io.ReadFull(br, head[:]); err != nil {
		return 0, "", 0, nil, err
	}
	if head[2] != '\r' || head[3] != '\n' {
		return 0, "", 0, nil, fmt.Errorf("udp packet is missing its CRLF")
	}
	payload := make([]byte, int(binary.BigEndian.Uint16(head[:2])))
	if _, err := io.ReadFull(br, payload); err != nil {
		return 0, "", 0, nil, err
	}
	return atyp, host, port, payload, nil
}

// writeTrojanPacket frames one datagram back onto the associate stream, its
// address naming the destination the reply came from.
func writeTrojanPacket(w io.Writer, atyp byte, host string, port int, payload []byte) error {
	var b []byte
	switch atyp {
	case 1:
		b = append(b, 1)
		b = append(b, net.ParseIP(host).To4()...)
	case 3:
		b = append(b, 3, byte(len(host)))
		b = append(b, host...)
	case 4:
		b = append(b, 4)
		b = append(b, net.ParseIP(host).To16()...)
	default:
		return fmt.Errorf("unexpected ATYP %d", atyp)
	}
	var pb [2]byte
	binary.BigEndian.PutUint16(pb[:], uint16(port))
	b = append(b, pb[:]...)
	var lb [2]byte
	binary.BigEndian.PutUint16(lb[:], uint16(len(payload)))
	b = append(b, lb[:]...)
	b = append(b, '\r', '\n')
	b = append(b, payload...)
	_, err := w.Write(b)
	return err
}

// trojanUDP serves a UDP associate (cmd 0x03): every packet's framed address
// picks its destination, and replies ride back framed with the destination's
// address — per-packet routing like a real node, not a single fixed uplink.
func trojanUDP(conn net.Conn, br *bufio.Reader) error {
	var wmu sync.Mutex
	conns := map[string]*net.UDPConn{}
	defer func() {
		for _, c := range conns {
			c.Close()
		}
	}()
	for {
		atyp, host, port, payload, err := trojanReadPacket(br)
		if err != nil {
			return err
		}
		key := net.JoinHostPort(host, strconv.Itoa(port))
		up := conns[key]
		if up == nil {
			ra, err := net.ResolveUDPAddr("udp", key)
			if err != nil {
				return err
			}
			up, err = net.DialUDP("udp", nil, ra)
			if err != nil {
				return err
			}
			conns[key] = up
			a, h, p := atyp, host, port
			go func(up *net.UDPConn) {
				buf := make([]byte, 65536)
				for {
					n, err := up.Read(buf)
					if err != nil {
						return
					}
					wmu.Lock()
					err = writeTrojanPacket(conn, a, h, p, buf[:n])
					wmu.Unlock()
					if err != nil {
						return
					}
				}
			}(up)
		}
		if _, err := up.Write(payload); err != nil {
			return err
		}
	}
}

const (
	password = "shadowcore-interop"
	keyLen   = 32
	tagLen   = 16
)

// method selects the AEAD, so the same framing is exercised over two cipher
// families: one from Go's standard library, one from x/crypto.
var method = "aes-256-gcm"

// -first-record-len: when >= 0, the node's first reply record carries exactly
// this many payload bytes. The peer deliberately does not enforce the 0x3FFF
// boundary on send, which is what lets the boundary be tested from outside.
var firstRecordLen = -1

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

// hkdfSHA256 is hkdfSHA1 with SHA-256 — Brook's subkey recipe (info "brook").
func hkdfSHA256(secret, salt []byte, info string, n int) []byte {
	prk := hmac.New(sha256.New, salt)
	prk.Write(secret)
	key := prk.Sum(nil)
	var out, t []byte
	for i := byte(1); len(out) < n; i++ {
		m := hmac.New(sha256.New, key)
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
func relayTo(conn net.Conn, initial []byte, host string, port uint16, rAEAD, wAEAD cipher.AEAD, rNonce, wNonce []byte) error {
	return relayChunked(conn, conn, initial, host, port, rAEAD, wAEAD, rNonce, wNonce, 0x3FFF)
}

// relayChunked is relayTo with a caller-set chunk cap — Brook's records are
// capped at 2014 plaintext bytes rather than Shadowsocks' 0x3FFF. src carries
// inbound records; it is conn unless a wrapping handshake left bytes buffered.
func relayChunked(conn net.Conn, src io.Reader, initial []byte, host string, port uint16, rAEAD, wAEAD cipher.AEAD, rNonce, wNonce []byte, cap int) error {
	up, err := net.Dial("tcp", net.JoinHostPort(host, strconv.Itoa(int(port))))
	if err != nil {
		fmt.Fprintf(os.Stderr, "dial %s:%d: %v\n", host, port, err)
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
		// One read becomes one record, so the buffer is capped at the
		// protocol's chunk boundary - a larger read would emit a record no
		// conforming peer should accept.
		buf := make([]byte, cap)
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
		payload, err := readRecord(src, rAEAD, rNonce)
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
			// -first-record-len pads the banner record to a chosen payload size,
			// so a gate can check the client's record-length boundary against a
			// peer that does not share it - including one that is over the limit.
			banner := []byte("SHADOWCORE-SS-OK")
			if firstRecordLen >= 0 {
				if firstRecordLen < len(banner) {
					return fmt.Errorf("-first-record-len %d < banner %d", firstRecordLen, len(banner))
				}
				pad := make([]byte, firstRecordLen)
				copy(pad, banner)
				banner = pad
			}
			if err := writeRecord(conn, wAEAD, wNonce, banner); err != nil {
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

// encodeSOCKSAddr renders host:port in ATYP form (1=v4, 3=domain, 4=v6),
// the same layout the Shadowsocks packet head and the SOCKS5 UDP header use.
func encodeSOCKSAddr(host string, port uint16) ([]byte, error) {
	ip := net.ParseIP(host)
	if v4 := ip.To4(); v4 != nil {
		out := append([]byte{1}, v4...)
		return append(out, byte(port>>8), byte(port)), nil
	}
	if ip != nil {
		out := append([]byte{4}, ip.To16()...)
		return append(out, byte(port>>8), byte(port)), nil
	}
	if len(host) > 255 {
		return nil, fmt.Errorf("domain %q too long", host)
	}
	out := append([]byte{3, byte(len(host))}, host...)
	return append(out, byte(port>>8), byte(port)), nil
}

// serveSSUDP is the datagram half of a Shadowsocks node: each packet is
// salt || seal(zero-nonce, addr || payload). The node decrypts, then answers
// as the destination would - the same plaintext back under a fresh salt,
// which is exactly an echo behind the requested address.
func serveSSUDP(port string, master []byte) error {
	addr, err := net.ResolveUDPAddr("udp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	sock, err := net.ListenUDP("udp", addr)
	if err != nil {
		return err
	}
	fmt.Printf("listening %s shadowsocks udp method %s\n", sock.LocalAddr().String(), method)
	buf := make([]byte, 65536)
	for {
		n, src, err := sock.ReadFromUDP(buf)
		if err != nil {
			return err
		}
		pkt := buf[:n]
		if len(pkt) < keyLen+tagLen {
			continue
		}
		aead, err := newAEAD(hkdfSHA1(master, pkt[:keyLen], "ss-subkey", keyLen))
		if err != nil {
			return err
		}
		plain, err := aead.Open(nil, make([]byte, aead.NonceSize()), pkt[keyLen:], nil)
		if err != nil {
			fmt.Fprintf(os.Stderr, "ss-udp: bad tag from %s\n", src)
			continue
		}
		salt := make([]byte, keyLen)
		if _, err := rand.Read(salt); err != nil {
			return err
		}
		wAEAD, err := newAEAD(hkdfSHA1(master, salt, "ss-subkey", keyLen))
		if err != nil {
			return err
		}
		sealed := wAEAD.Seal(nil, make([]byte, wAEAD.NonceSize()), plain, nil)
		out := append(salt, sealed...)
		if _, err := sock.WriteToUDP(out, src); err != nil {
			return err
		}
		fmt.Printf("ss-udp: echoed %d bytes to %s\n", len(plain), src)
	}
}

// serveUDPEcho is a plain datagram echoer, the destination a direct-backend
// association is pointed at.
func serveUDPEcho(port string) error {
	addr, err := net.ResolveUDPAddr("udp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	sock, err := net.ListenUDP("udp", addr)
	if err != nil {
		return err
	}
	fmt.Printf("listening %s udp echo\n", sock.LocalAddr().String())
	buf := make([]byte, 65536)
	for {
		n, src, err := sock.ReadFromUDP(buf)
		if err != nil {
			return err
		}
		if _, err := sock.WriteToUDP(buf[:n], src); err != nil {
			return err
		}
	}
}

// udpAssociate exercises a SOCKS5 UDP ASSOCIATE: handshake on TCP, send one
// [00 00 00 ATYP dst payload] datagram to the bound endpoint, and require
// the echo back wrapped in the responder's address.
func udpAssociate(proxy, dst string) error {
	c, err := net.DialTimeout("tcp", proxy, 5*time.Second)
	if err != nil {
		return err
	}
	defer c.Close()
	c.SetDeadline(time.Now().Add(10 * time.Second))
	if _, err := c.Write([]byte{5, 1, 0}); err != nil {
		return err
	}
	m := make([]byte, 2)
	if _, err := io.ReadFull(c, m); err != nil {
		return err
	}
	if m[0] != 5 || m[1] != 0 {
		return fmt.Errorf("method reply %v", m)
	}
	// ASSOCIATE with the conventional empty hint.
	if _, err := c.Write([]byte{5, 3, 0, 1, 0, 0, 0, 0, 0, 0}); err != nil {
		return err
	}
	rep := make([]byte, 4)
	if _, err := io.ReadFull(c, rep); err != nil {
		return err
	}
	if rep[0] != 5 || rep[1] != 0 {
		return fmt.Errorf("associate refused: rep=%d", rep[1])
	}
	var bndPort uint16
	switch rep[3] {
	case 1:
		b := make([]byte, 6)
		if _, err := io.ReadFull(c, b); err != nil {
			return err
		}
		bndPort = binary.BigEndian.Uint16(b[4:6])
	case 4:
		b := make([]byte, 18)
		if _, err := io.ReadFull(c, b); err != nil {
			return err
		}
		bndPort = binary.BigEndian.Uint16(b[16:18])
	default:
		return fmt.Errorf("associate reply atyp %d", rep[3])
	}
	if bndPort == 0 {
		return fmt.Errorf("associate reply carried no port")
	}

	host, portS, err := net.SplitHostPort(dst)
	if err != nil {
		return err
	}
	port, err := strconv.Atoi(portS)
	if err != nil {
		return err
	}
	addr, err := encodeSOCKSAddr(host, uint16(port))
	if err != nil {
		return err
	}
	u, err := net.ListenUDP("udp", &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1), Port: 0})
	if err != nil {
		return err
	}
	defer u.Close()
	u.SetDeadline(time.Now().Add(10 * time.Second))
	pkt := append([]byte{0, 0, 0}, addr...)
	pkt = append(pkt, []byte("ping-udp")...)
	bnd := &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1), Port: int(bndPort)}
	if _, err := u.WriteToUDP(pkt, bnd); err != nil {
		return err
	}
	rbuf := make([]byte, 2048)
	n, from, err := u.ReadFromUDP(rbuf)
	if err != nil {
		return err
	}
	got := rbuf[:n]
	if len(got) < 4 || got[0] != 0 || got[1] != 0 {
		return fmt.Errorf("reply not a SOCKS5 datagram: %v", got[:min(n, 4)])
	}
	// The reply's source address must be the destination we addressed.
	var hEnd int
	switch got[3] {
	case 1:
		hEnd = 3 + 7
	case 3:
		hEnd = 3 + 2 + int(got[4]) + 2
	case 4:
		hEnd = 3 + 19
	default:
		return fmt.Errorf("reply atyp %d", got[3])
	}
	if n <= hEnd {
		return fmt.Errorf("reply header truncated: %d < %d", n, hEnd)
	}
	payload := got[hEnd:]
	if string(payload) != "ping-udp" {
		return fmt.Errorf("payload %q != ping-udp", payload)
	}
	fmt.Printf("udp-assoc: %d-byte echo from %s via %s\n", len(payload), from, proxy)
	return nil
}

// writeSocksAddr serializes `ATYP addr port` (no length/CRLF — the SOCKS5
// reply and datagram shapes).
func writeSocksAddr(b []byte, atyp byte, host string, port int) ([]byte, error) {
	switch atyp {
	case 1:
		b = append(b, 1)
		v4 := net.ParseIP(host).To4()
		if v4 == nil {
			return nil, fmt.Errorf("atyp1 with non-v4 %q", host)
		}
		b = append(b, v4...)
	case 3:
		b = append(b, 3, byte(len(host)))
		b = append(b, host...)
	case 4:
		b = append(b, 4)
		v6 := net.ParseIP(host).To16()
		if v6 == nil {
			return nil, fmt.Errorf("atyp4 with non-ip %q", host)
		}
		b = append(b, v6...)
	default:
		return nil, fmt.Errorf("unexpected ATYP %d", atyp)
	}
	var pb [2]byte
	binary.BigEndian.PutUint16(pb[:], uint16(port))
	return append(b, pb[:]...), nil
}

// socks5Handle runs an independent SOCKS5 exchange: greeting -> optional
// userpass auth -> CONNECT or UDP ASSOCIATE. `-socks5-user/-socks5-pass`
// non-empty makes the server pick method 2 and verify `01 ulen u plen p`.
func socks5Handle(conn net.Conn, user, pass string) error {
	defer conn.Close()
	br := bufio.NewReader(conn)
	// Greeting: ver, nmethods, methods.
	head := make([]byte, 2)
	if _, err := io.ReadFull(br, head); err != nil {
		return err
	}
	if head[0] != 5 {
		return fmt.Errorf("socks5: version %d", head[0])
	}
	methods := make([]byte, int(head[1]))
	if _, err := io.ReadFull(br, methods); err != nil {
		return err
	}
	wantAuth := user != "" && pass != ""
	var pick byte
	if wantAuth {
		pick = 2
		ok := false
		for _, m := range methods {
			if m == 2 {
				ok = true
			}
		}
		if !ok {
			conn.Write([]byte{5, 0xff})
			return fmt.Errorf("socks5: client offered no userpass")
		}
	} else {
		pick = 0
		ok := false
		for _, m := range methods {
			if m == 0 {
				ok = true
			}
		}
		if !ok {
			conn.Write([]byte{5, 0xff})
			return fmt.Errorf("socks5: client offered no no-auth")
		}
	}
	if _, err := conn.Write([]byte{5, pick}); err != nil {
		return err
	}
	if pick == 2 {
		// RFC 1929: ver ulen user plen pass -> ver status.
		neg := make([]byte, 2)
		if _, err := io.ReadFull(br, neg); err != nil {
			return err
		}
		if neg[0] != 1 {
			return fmt.Errorf("socks5: userpass version %d", neg[0])
		}
		ub := make([]byte, int(neg[1]))
		if _, err := io.ReadFull(br, ub); err != nil {
			return err
		}
		plb := make([]byte, 1)
		if _, err := io.ReadFull(br, plb); err != nil {
			return err
		}
		pb := make([]byte, int(plb[0]))
		if _, err := io.ReadFull(br, pb); err != nil {
			return err
		}
		status := byte(0)
		if string(ub) != user || string(pb) != pass {
			status = 1
		}
		if _, err := conn.Write([]byte{1, status}); err != nil {
			return err
		}
		if status != 0 {
			return fmt.Errorf("socks5: bad credentials")
		}
	}
	// Request: ver cmd rsv atyp addr port.
	req := make([]byte, 3)
	if _, err := io.ReadFull(br, req); err != nil {
		return err
	}
	if req[0] != 5 {
		return fmt.Errorf("socks5: request version %d", req[0])
	}
	_, host, port, err := trojanReadAddr(br)
	if err != nil {
		return err
	}
	switch req[1] {
	case 1: // CONNECT — reply bound 0.0.0.0:0 then relay.
		up, err := net.Dial("tcp", net.JoinHostPort(host, strconv.Itoa(port)))
		if err != nil {
			rep, _ := writeSocksAddr([]byte{5, 4, 0}, 1, "0.0.0.0", 0)
			conn.Write(rep)
			return err
		}
		defer up.Close()
		rep, _ := writeSocksAddr([]byte{5, 0, 0}, 1, "0.0.0.0", 0)
		if _, err := conn.Write(rep); err != nil {
			return err
		}
		// Buffered request bytes already read past the head ride first.
		if br.Buffered() > 0 {
			io.CopyN(up, br, int64(br.Buffered()))
		}
		done := make(chan struct{})
		go func() {
			defer close(done)
			io.Copy(conn, up)
		}()
		io.Copy(up, br)
		<-done
		return nil
	case 3: // UDP ASSOCIATE — open the relay socket, reply its bound addr.
		usock, err := net.ListenUDP("udp", &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1), Port: 0})
		if err != nil {
			return err
		}
		defer usock.Close()
		bound := usock.LocalAddr().(*net.UDPAddr)
		rep, _ := writeSocksAddr([]byte{5, 0, 0}, 1, bound.IP.String(), bound.Port)
		if _, err := conn.Write(rep); err != nil {
			return err
		}
		return socks5UDPRelay(usock, conn)
	default:
		rep, _ := writeSocksAddr([]byte{5, 7, 0}, 1, "0.0.0.0", 0)
		conn.Write(rep)
		return fmt.Errorf("socks5: cmd %d", req[1])
	}
}

// socks5UDPRelay frames `00 00 00 atyp addr port payload` both ways between
// the associate's UDP socket and per-destination uplinks; TCP `conn` is only
// kept so the association dies when it does.
func socks5UDPRelay(usock *net.UDPConn, conn net.Conn) error {
	go func() {
		io.Copy(io.Discard, conn)
		usock.Close()
	}()
	conns := map[string]*net.UDPConn{}
	var client *net.UDPAddr
	defer func() {
		for _, c := range conns {
			c.Close()
		}
	}()
	buf := make([]byte, 65536)
	for {
		n, from, err := usock.ReadFromUDP(buf)
		if err != nil {
			return err
		}
		pkt := buf[:n]
		if len(pkt) < 4 || pkt[0] != 0 || pkt[1] != 0 || pkt[2] != 0 {
			continue
		}
		// Parse `atyp addr port` inline (packet-local, no reader).
		atyp := pkt[3]
		var host string
		var used int
		switch atyp {
		case 1:
			if len(pkt) < 4+4+2 {
				continue
			}
			host = net.IP(pkt[4:8]).String()
			used = 4 + 4
		case 4:
			if len(pkt) < 4+16+2 {
				continue
			}
			host = net.IP(pkt[4:20]).String()
			used = 4 + 16
		case 3:
			if len(pkt) < 5 {
				continue
			}
			l := int(pkt[4])
			if len(pkt) < 5+l+2 {
				continue
			}
			host = string(pkt[5 : 5+l])
			used = 5 + l
		default:
			continue
		}
		port := int(binary.BigEndian.Uint16(pkt[used : used+2]))
		payload := pkt[used+2:]
		if client == nil {
			client = from
		}
		key := net.JoinHostPort(host, strconv.Itoa(port))
		up := conns[key]
		if up == nil {
			ra, err := net.ResolveUDPAddr("udp", key)
			if err != nil {
				continue
			}
			up, err = net.DialUDP("udp", nil, ra)
			if err != nil {
				continue
			}
			conns[key] = up
			a, h, p := atyp, host, port
			go func(up *net.UDPConn) {
				rb := make([]byte, 65536)
				for {
					rn, err := up.Read(rb)
					if err != nil || client == nil {
						return
					}
					head, err := writeSocksAddr([]byte{0, 0, 0}, a, h, p)
					if err != nil {
						return
					}
					usock.WriteToUDP(append(head, rb[:rn]...), client)
				}
			}(up)
		}
		up.Write(payload)
	}
}

// serveHTTPConnect is an independent HTTP CONNECT proxy: read the request
// head, require status-shaped `CONNECT`, answer 200, relay.
func serveHTTPConnect(ln net.Listener) error {
	for {
		c, err := ln.Accept()
		if err != nil {
			return err
		}
		go func(conn net.Conn) {
			defer conn.Close()
			br := bufio.NewReader(conn)
			line, err := br.ReadString('\n')
			if err != nil {
				return
			}
			if !strings.HasPrefix(line, "CONNECT ") {
				conn.Write([]byte("HTTP/1.1 405 Method Not Allowed\r\nContent-Length: 0\r\n\r\n"))
				return
			}
			// Drain the remaining headers.
			for {
				l, err := br.ReadString('\n')
				if err != nil {
					return
				}
				if l == "\r\n" {
					break
				}
			}
			// CONNECT host:port
			tgt := strings.TrimSuffix(strings.TrimPrefix(line, "CONNECT "), " HTTP/1.1\r\n")
			up, err := net.Dial("tcp", tgt)
			if err != nil {
				conn.Write([]byte("HTTP/1.1 502 Bad Gateway\r\nContent-Length: 0\r\n\r\n"))
				return
			}
			defer up.Close()
			if _, err := conn.Write([]byte("HTTP/1.1 200 OK\r\nServer: Caddy\r\n\r\n")); err != nil {
				return
			}
			done := make(chan struct{})
			go func() {
				defer close(done)
				io.Copy(conn, up)
			}()
			io.Copy(up, br)
			<-done
		}(c)
	}
}

// --- Brook ---
//
// The brook backend is the SS record layer in its mode-8 shape: a 12-byte
// salt leads each direction, the subkey is HKDF-SHA256(password, salt,
// "brook"), and records are seal(len:2BE) || seal(payload) capped at 2014
// plaintext bytes. The first record is the request head
// [stamp:4BE][atyp][addr][port] — an even stamp is a TCP stream, an odd one a
// datagram association.

const brookSaltLen = 12
const brookCap = 2014

func brookAEAD(password, salt []byte) (cipher.AEAD, error) {
	block, err := aes.NewCipher(hkdfSHA256(password, salt, "brook", 32))
	if err != nil {
		return nil, err
	}
	return cipher.NewGCM(block)
}

func serveBrook(port, password, obfs, tlsCertPath string) error {
	ln, err := net.Listen("tcp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	if obfs == "wss" {
		cert, der, err := selfSignedCert("brook.test")
		if err != nil {
			return err
		}
		if tlsCertPath != "" {
			if err := os.WriteFile(tlsCertPath, der, 0o600); err != nil {
				return err
			}
		}
		ln = tls.NewListener(ln, &tls.Config{Certificates: []tls.Certificate{cert}})
	}
	fmt.Printf("listening %s brook obfs=%q\n", ln.Addr(), obfs)
	for {
		c, err := ln.Accept()
		if err != nil {
			return err
		}
		go func() {
			if err := brookServe(c, obfs, []byte(password)); err != nil {
				fmt.Fprintf(os.Stderr, "brook: %v\n", err)
			}
		}()
	}
}

// brookWSUpgrade consumes the client's HTTP upgrade request (request line +
// headers through the blank line) and answers 101. The returned reader holds
// any bytes the client already sent past the headers — they belong to the
// encrypted stream.
func brookWSUpgrade(conn net.Conn) (*bufio.Reader, error) {
	br := bufio.NewReader(conn)
	for {
		line, err := br.ReadString('\n')
		if err != nil {
			return nil, fmt.Errorf("obfs request: %w", err)
		}
		if line == "\r\n" || line == "\n" {
			break
		}
	}
	_, err := conn.Write([]byte("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n\r\n"))
	return br, err
}

func brookServe(conn net.Conn, obfs string, password []byte) error {
	defer conn.Close()
	var src io.Reader = conn
	if obfs == "ws" || obfs == "wss" {
		br, err := brookWSUpgrade(conn)
		if err != nil {
			return err
		}
		src = br
	} else if obfs != "" {
		return fmt.Errorf("brook obfs %q is not implemented by the peer", obfs)
	}
	return brookHandle(conn, src, password)
}

func brookHandle(conn net.Conn, src io.Reader, password []byte) error {
	salt := make([]byte, brookSaltLen)
	if _, err := io.ReadFull(src, salt); err != nil {
		return fmt.Errorf("client salt: %w", err)
	}
	rAEAD, err := brookAEAD(password, salt)
	if err != nil {
		return err
	}
	rNonce := make([]byte, rAEAD.NonceSize())

	outSalt := make([]byte, brookSaltLen)
	if _, err := rand.Read(outSalt); err != nil {
		return err
	}
	wAEAD, err := brookAEAD(password, outSalt)
	if err != nil {
		return err
	}
	wNonce := make([]byte, wAEAD.NonceSize())
	if _, err := conn.Write(outSalt); err != nil {
		return err
	}

	head, err := readRecord(src, rAEAD, rNonce)
	if err != nil {
		return fmt.Errorf("request head: %w", err)
	}
	if len(head) < 8 {
		return fmt.Errorf("request head of %d bytes is too short", len(head))
	}
	stamp := binary.BigEndian.Uint32(head[:4])
	atyp := head[4]
	var host string
	var off int
	switch atyp {
	case 1:
		host = net.IP(head[5:9]).String()
		off = 9
	case 3:
		l := int(head[5])
		host = string(head[6 : 6+l])
		off = 6 + l
	case 4:
		host = net.IP(head[5:21]).String()
		off = 21
	default:
		return fmt.Errorf("unexpected ATYP %d", atyp)
	}
	port := binary.BigEndian.Uint16(head[off : off+2])
	fmt.Printf("brook target %s:%d (stamp %08x, %s)\n", host, port, stamp,
		map[bool]string{true: "udp", false: "tcp"}[stamp&1 == 1])

	if stamp&1 == 0 {
		// Even stamp: a TCP stream. Everything after the head is relay payload.
		return relayChunked(conn, src, nil, host, port, rAEAD, wAEAD, rNonce, wNonce, brookCap)
	}
	// Odd stamp: a datagram association — one record per datagram to the
	// associated target, replies ride back as records.
	return brookUDP(conn, src, host, port, rAEAD, wAEAD, rNonce, wNonce)
}

// brookUDP runs the odd-stamp datagram association: inbound records are sent
// to the associated address as UDP datagrams, replies come back as records.
func brookUDP(conn net.Conn, src io.Reader, host string, port uint16, rAEAD, wAEAD cipher.AEAD, rNonce, wNonce []byte) error {
	up, err := net.Dial("udp", net.JoinHostPort(host, strconv.Itoa(int(port))))
	if err != nil {
		fmt.Fprintf(os.Stderr, "udp dial %s:%d: %v\n", host, port, err)
		return nil
	}
	defer up.Close()

	done := make(chan struct{})
	go func() {
		defer close(done)
		buf := make([]byte, 64*1024)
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
		payload, err := readRecord(src, rAEAD, rNonce)
		if err == io.EOF {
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

// A GFW.Press node, for the Windows client's wire contract:
//
//	[iv16][CFB("%08d,%05d" body+16,noise)][iv16][CFB(body)][noise]
//	key = base64_decode(hex(md5(password)))[24]  AES-192-CFB
//
// The first packet's body must be a CONNECT request; the server dials the
// authority it names, answers with a framed response, then relays packet
// bodies in both directions.
func gfwPressKey(password string) []byte {
	sum := md5.Sum([]byte(password))
	key, err := base64.StdEncoding.DecodeString(hex.EncodeToString(sum[:]))
	if err != nil || len(key) != 24 {
		panic("gfw.press key derivation")
	}
	return key
}

// gfwReadPacket reads one framed packet and returns its plaintext body.
func gfwReadPacket(conn net.Conn, block cipher.Block) ([]byte, error) {
	head := make([]byte, 30)
	if _, err := io.ReadFull(conn, head); err != nil {
		return nil, err
	}
	cipher.NewCFBDecrypter(block, head[:16]).XORKeyStream(head[16:], head[16:])
	if head[24] != ',' {
		return nil, fmt.Errorf("gfw.press: malformed length header")
	}
	f1, err1 := strconv.Atoi(strings.TrimSpace(string(head[16:24])))
	f2, err2 := strconv.Atoi(strings.TrimSpace(string(head[25:30])))
	if err1 != nil || err2 != nil || f1 < 16 || f2 < 0 {
		return nil, fmt.Errorf("gfw.press: malformed length header")
	}
	iv2 := make([]byte, 16)
	if _, err := io.ReadFull(conn, iv2); err != nil {
		return nil, err
	}
	body := make([]byte, f1-16)
	if _, err := io.ReadFull(conn, body); err != nil {
		return nil, err
	}
	cipher.NewCFBDecrypter(block, iv2).XORKeyStream(body, body)
	if f2 > 0 {
		if _, err := io.ReadFull(conn, make([]byte, f2)); err != nil {
			return nil, err
		}
	}
	return body, nil
}

// gfwWritePacket frames one body under the connection's send IV.
func gfwWritePacket(conn net.Conn, block cipher.Block, iv, body []byte) error {
	noise := 0
	if len(body) <= 0x7ff {
		var nb [1]byte
		if _, err := rand.Read(nb[:]); err != nil {
			return err
		}
		noise = int(nb[0])
	}
	buf := make([]byte, 46+len(body)+noise)
	copy(buf[46:], body)
	cipher.NewCFBEncrypter(block, iv).XORKeyStream(buf[46:], buf[46:])
	copy(buf[16:30], fmt.Sprintf("%08d,%05d", len(body)+16, noise))
	cipher.NewCFBEncrypter(block, iv).XORKeyStream(buf[16:30], buf[16:30])
	copy(buf[:16], iv)
	copy(buf[30:46], iv)
	if _, err := rand.Read(buf[46+len(body):]); err != nil {
		return err
	}
	_, err := conn.Write(buf)
	return err
}

func gfwHandle(conn net.Conn, key []byte) error {
	defer conn.Close()
	block, err := aes.NewCipher(key)
	if err != nil {
		return err
	}
	req, err := gfwReadPacket(conn, block)
	if err != nil {
		return err
	}
	fields := strings.Fields(string(req))
	if len(fields) < 2 || fields[0] != "CONNECT" {
		return fmt.Errorf("gfw.press: expected CONNECT, got %q", fields)
	}
	up, err := net.DialTimeout("tcp", fields[1], 10*time.Second)
	if err != nil {
		return fmt.Errorf("gfw.press: dial %s: %w", fields[1], err)
	}
	defer up.Close()
	fmt.Printf("gfw.press: relay %s\n", fields[1])
	// The CONNECT response rides a packet whose body the client's
	// first-packet latch consumes; an empty body keeps that deterministic
	// under any TCP segmentation.
	siv := make([]byte, 16)
	if _, err := rand.Read(siv); err != nil {
		return err
	}
	if err := gfwWritePacket(conn, block, siv, nil); err != nil {
		return err
	}
	done := make(chan struct{})
	go func() {
		defer close(done)
		for {
			body, err := gfwReadPacket(conn, block)
			if err != nil {
				up.Close()
				return
			}
			if _, err := up.Write(body); err != nil {
				return
			}
		}
	}()
	buf := make([]byte, 32*1024)
	for {
		n, err := up.Read(buf)
		if n > 0 {
			if werr := gfwWritePacket(conn, block, siv, buf[:n]); werr != nil {
				return werr
			}
		}
		if err != nil {
			<-done
			return nil
		}
	}
}

func serveGfwPress(port, password string) error {
	ln, err := net.Listen("tcp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	fmt.Println("gfw.press listening on", ln.Addr())
	key := gfwPressKey(password)
	for {
		conn, err := ln.Accept()
		if err != nil {
			return err
		}
		go func() {
			if err := gfwHandle(conn, key); err != nil {
				fmt.Fprintln(os.Stderr, "gfw.press:", err)
			}
		}()
	}
}

// A Gost relay node, for the Windows client's `Relay` backend:
//
//	handshake: 01 | 0x80?udp : 0x00 | rest:2BE |
//	           [01 authlen:2BE ulen:1 user plen:1 pass] |
//	           02 addrlen:2BE [atyp|addr|port]
//	response:  01 00 00 00
//	tcp mode:  transparent pipe after the response
//	udp mode:  [len:2BE][payload] frames each way; each payload is a raw
//	           datagram to the handshake's named target.
func gostHandle(conn net.Conn) error {
	defer conn.Close()
	head := make([]byte, 4)
	if _, err := io.ReadFull(conn, head); err != nil {
		return err
	}
	if head[0] != 1 {
		return fmt.Errorf("gost: bad version %d", head[0])
	}
	datagram := head[1]&0x80 != 0
	rest := int(binary.BigEndian.Uint16(head[2:4]))
	body := make([]byte, rest)
	if _, err := io.ReadFull(conn, body); err != nil {
		return err
	}
	var host string
	var port uint16
	for len(body) >= 3 {
		t := body[0]
		l := int(binary.BigEndian.Uint16(body[1:3]))
		body = body[3:]
		if l > len(body) {
			return fmt.Errorf("gost: tlv %d overruns", t)
		}
		tlv := body[:l]
		body = body[l:]
		if t == 2 {
			if len(tlv) < 1 {
				return fmt.Errorf("gost: short addr")
			}
			switch tlv[0] {
			case 1:
				host = net.IP(tlv[1:5]).String()
				port = binary.BigEndian.Uint16(tlv[5:7])
			case 3:
				hl := int(tlv[1])
				host = string(tlv[2 : 2+hl])
				port = binary.BigEndian.Uint16(tlv[2+hl : 4+hl])
			case 4:
				host = net.IP(tlv[1:17]).String()
				port = binary.BigEndian.Uint16(tlv[17:19])
			}
		}
		// t == 1 is the auth TLV; this peer accepts any credentials.
	}
	if host == "" {
		return fmt.Errorf("gost: no address tlv")
	}
	target := net.JoinHostPort(host, strconv.Itoa(int(port)))
	if datagram {
		return gostUdpRelay(conn, target)
	}
	up, err := net.DialTimeout("tcp", target, 10*time.Second)
	if err != nil {
		return fmt.Errorf("gost: dial %s: %w", target, err)
	}
	defer up.Close()
	fmt.Printf("gost: relay %s\n", target)
	if _, err := conn.Write([]byte{1, 0, 0, 0}); err != nil {
		return err
	}
	done := make(chan struct{})
	go func() {
		io.Copy(up, conn)
		up.Close()
		close(done)
	}()
	io.Copy(conn, up)
	<-done
	return nil
}

func gostUdpRelay(conn net.Conn, target string) error {
	up, err := net.DialTimeout("udp", target, 10*time.Second)
	if err != nil {
		return fmt.Errorf("gost: dial %s: %w", target, err)
	}
	defer up.Close()
	fmt.Printf("gost: udp relay %s\n", target)
	if _, err := conn.Write([]byte{1, 0, 0, 0}); err != nil {
		return err
	}
	done := make(chan struct{})
	go func() {
		defer close(done)
		b := make([]byte, 65535)
		for {
			n, err := up.Read(b)
			if err != nil {
				return
			}
			fr := make([]byte, 2+n)
			binary.BigEndian.PutUint16(fr, uint16(n))
			copy(fr[2:], b[:n])
			if _, err := conn.Write(fr); err != nil {
				return
			}
		}
	}()
	for {
		var lb [2]byte
		if _, err := io.ReadFull(conn, lb[:]); err != nil {
			<-done
			return nil
		}
		p := make([]byte, int(binary.BigEndian.Uint16(lb[:])))
		if _, err := io.ReadFull(conn, p); err != nil {
			<-done
			return nil
		}
		if _, err := up.Write(p); err != nil {
			<-done
			return nil
		}
	}
}

// An HTTP/2 CONNECT relay (h2c, prior-knowledge): `:authority` names the
// target; `sp.*.udp-over-tcp.arpa` authorities switch the DATA stream into
// the UoT frame dialect (`[01][addr][len][p]` once then `[len][p]` on v2,
// `[addr][len][p]` per packet on v1 — replies on v1 carry the source's
// tagged address).
func serveHttp2(port string) error {
	h2s := &http2.Server{}
	ln, err := net.Listen("tcp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	fmt.Println("http2 connect listening on", ln.Addr())
	handler := http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if r.Method != http.MethodConnect {
			w.WriteHeader(405)
			return
		}
		target := r.Host // :authority lands in Host for CONNECT
		if target == "_udp2" {
			w.WriteHeader(200)
			w.(http.Flusher).Flush()
			h2TrustTunnel(w, r.Body)
			return
		}
		if strings.HasSuffix(target, "udp-over-tcp.arpa:0") {
			w.WriteHeader(200)
			w.(http.Flusher).Flush()
			h2UoT(w, r.Body, strings.Contains(target, "v2"))
			return
		}
		up, err := net.DialTimeout("tcp", target, 10*time.Second)
		if err != nil {
			fmt.Fprintln(os.Stderr, "http2: dial", target, err)
			w.WriteHeader(502)
			return
		}
		defer up.Close()
		fmt.Printf("http2: relay %s\n", target)
		w.WriteHeader(200)
		w.(http.Flusher).Flush()
		done := make(chan struct{})
		go func() {
			io.Copy(up, r.Body)
			up.Close()
			close(done)
		}()
		// upstream → client: write + flush per chunk so DATA frames leave
		// immediately rather than coalescing in the h2 write buffer.
		buf := make([]byte, 16384)
		for {
			n, err := up.Read(buf)
			if n > 0 {
				if _, werr := w.Write(buf[:n]); werr != nil {
					break
				}
				w.(http.Flusher).Flush()
			}
			if err != nil {
				break
			}
		}
		<-done
	})
	for {
		conn, err := ln.Accept()
		if err != nil {
			return err
		}
		go h2s.ServeConn(conn, &http2.ServeConnOpts{Handler: handler})
	}
}

// UoT frame pump over an h2 request body: v2 frames `[len][p]` after the
// `[01][addr]` latch; v1 carries `[tag][addr][port][len][p]` per datagram.
func h2UoT(w http.ResponseWriter, body io.Reader, v2 bool) {
	var up *net.UDPConn
	defer func() {
		if up != nil {
			up.Close()
		}
	}()
	readN := func(n int) ([]byte, error) {
		b := make([]byte, n)
		_, err := io.ReadFull(body, b)
		return b, err
	}
	dialFrom := func(addr []byte) error {
		var host string
		var port uint16
		switch addr[0] {
		case 0:
			host = net.IP(addr[1:5]).String()
			port = binary.BigEndian.Uint16(addr[5:7])
		case 1:
			host = net.IP(addr[1:17]).String()
			port = binary.BigEndian.Uint16(addr[17:19])
		case 2:
			hl := int(addr[1])
			host = string(addr[2 : 2+hl])
			port = binary.BigEndian.Uint16(addr[2+hl : 4+hl])
		default:
			return fmt.Errorf("uot: bad atyp %d", addr[0])
		}
		ua, err := net.ResolveUDPAddr("udp", net.JoinHostPort(host, strconv.Itoa(int(port))))
		if err != nil {
			return err
		}
		up, err = net.DialUDP("udp", nil, ua)
		return err
	}
	// uot addr: tag byte then the typed address + port
	readAddr := func() ([]byte, error) {
		t, err := readN(1)
		if err != nil {
			return nil, err
		}
		var addr []byte
		switch t[0] {
		case 0:
			addr, err = readN(4 + 2)
		case 1:
			addr, err = readN(16 + 2)
		case 2:
			var hl []byte
			hl, err = readN(1)
			if err == nil {
				var rest []byte
				rest, err = readN(int(hl[0]) + 2)
				addr = append(hl, rest...)
			}
		default:
			err = fmt.Errorf("uot: bad atyp %d", t[0])
		}
		if err != nil {
			return nil, err
		}
		return append([]byte{t[0]}, addr...), nil
	}
	// reply writer: frames `p` per dialect, crediting the source address on v1
	writePkt := func(p []byte) {
		var fr []byte
		if v2 {
			fr = make([]byte, 2+len(p))
			binary.BigEndian.PutUint16(fr, uint16(len(p)))
			copy(fr[2:], p)
		} else {
			ra := up.RemoteAddr().(*net.UDPAddr)
			fr = make([]byte, 0, len(p)+9)
			if ip4 := ra.IP.To4(); ip4 != nil {
				fr = append(fr, 0)
				fr = append(fr, ip4...)
			} else {
				fr = append(fr, 1)
				fr = append(fr, ra.IP.To16()...)
			}
			var pb [2]byte
			binary.BigEndian.PutUint16(pb[:], uint16(ra.Port))
			fr = append(fr, pb[:]...)
			var lb [2]byte
			binary.BigEndian.PutUint16(lb[:], uint16(len(p)))
			fr = append(fr, lb[:]...)
			fr = append(fr, p...)
		}
		w.Write(fr)
		w.(http.Flusher).Flush()
	}
	// upstream → client pump once dialed
	go func() {
		for up == nil {
			time.Sleep(5 * time.Millisecond)
		}
		b := make([]byte, 65535)
		for {
			n, err := up.Read(b)
			if err != nil {
				return
			}
			writePkt(append([]byte(nil), b[:n]...))
		}
	}()
	latched := false
	for {
		var payload []byte
		if !v2 || !latched {
			// v1 frames always carry the address; v2's first frame does,
			// behind the 0x01 request tag.
			if v2 {
				tag, err := readN(1)
				if err != nil {
					return
				}
				if tag[0] != 0x01 {
					return
				}
			}
			addr, err := readAddr()
			if err != nil {
				return
			}
			if up == nil {
				if err := dialFrom(addr); err != nil {
					return
				}
				fmt.Printf("http2: uot relay %s\n", up.RemoteAddr())
			}
			latched = true
		}
		lb, err := readN(2)
		if err != nil {
			return
		}
		payload, err = readN(int(binary.BigEndian.Uint16(lb)))
		if err != nil {
			return
		}
		if up != nil {
			up.Write(payload)
		}
	}
}

// TrustTunnel UDP pump: client frames `[BE32(p+37)][37B hdr][p]` carry the
// raw destination — v4 at offset 34 / v6 at 22, port at 38 — and replies
// are `[BE32(36+p)][36B hdr][p]`, the parseUdp dialect.
func h2TrustTunnel(w http.ResponseWriter, body io.Reader) {
	var up *net.UDPConn
	defer func() {
		if up != nil {
			up.Close()
		}
	}()
	readN := func(n int) ([]byte, error) {
		b := make([]byte, n)
		_, err := io.ReadFull(body, b)
		return b, err
	}
	writePkt := func(p []byte) {
		fr := make([]byte, 40+len(p))
		binary.BigEndian.PutUint32(fr, uint32(36+len(p)))
		copy(fr[40:], p)
		w.Write(fr)
		w.(http.Flusher).Flush()
	}
	go func() {
		for up == nil {
			time.Sleep(5 * time.Millisecond)
		}
		b := make([]byte, 65535)
		for {
			n, err := up.Read(b)
			if err != nil {
				return
			}
			writePkt(append([]byte(nil), b[:n]...))
		}
	}()
	for {
		lb, err := readN(4)
		if err != nil {
			return
		}
		bl := int(binary.BigEndian.Uint32(lb))
		frame, err := readN(bl)
		if err != nil || bl < 37 {
			return
		}
		if up == nil {
			var host string
			if !bytes.Equal(frame[18:30], make([]byte, 12)) {
				host = net.IP(frame[18:34]).String()
			} else {
				host = net.IP(frame[30:34]).String()
			}
			ua, err := net.ResolveUDPAddr("udp", net.JoinHostPort(
				host, strconv.Itoa(int(binary.BigEndian.Uint16(frame[34:36])))))
			if err != nil {
				return
			}
			up, err = net.DialUDP("udp", nil, ua)
			if err != nil {
				return
			}
			fmt.Printf("http2: trusttunnel relay %s\n", up.RemoteAddr())
		}
		up.Write(frame[37:])
	}
}

func serveGost(port string) error {
	ln, err := net.Listen("tcp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	fmt.Println("gost relay listening on", ln.Addr())
	for {
		conn, err := ln.Accept()
		if err != nil {
			return err
		}
		go func() {
			if err := gostHandle(conn); err != nil {
				fmt.Fprintln(os.Stderr, "gost:", err)
			}
		}()
	}
}

// --- vmess/vless over h2|grpc (the DLWHTTP2Session dialect) ---------------
//
// `supportsHTTP2` routes the backend onto a shared HTTP/2 session: each
// member conn is one request stream. `obfs=h2` sends `PUT` and raw DATA
// payloads; `obfs=grpc` sends `POST` + `content-type: application/grpc` and
// wraps every DATA payload as `00 || len:4BE || 0A || varint(len) || p`.
// The vmess/vless head and body ride inside that stream, so the QUIC legs'
// codecs serve them unchanged.
type rwc struct {
	io.Reader
	io.Writer
	io.Closer
}

// grpcBodyReader deparses `[0][mlen:4BE][0x0A][varint][payload]` messages
// off the request body — the same contract `parseGrpc:` runs.
type grpcBodyReader struct {
	r   io.Reader
	buf []byte
}

func (g *grpcBodyReader) Read(p []byte) (int, error) {
	for len(g.buf) == 0 {
		hdr := make([]byte, 5)
		if _, err := io.ReadFull(g.r, hdr); err != nil {
			return 0, err
		}
		if hdr[0] != 0 {
			return 0, fmt.Errorf("grpc: compression identifier %x", hdr[0])
		}
		mlen := binary.BigEndian.Uint32(hdr[1:])
		msg := make([]byte, mlen)
		if _, err := io.ReadFull(g.r, msg); err != nil {
			return 0, err
		}
		if len(msg) == 0 || msg[0] != 0x0a {
			return 0, fmt.Errorf("grpc: bad field tag")
		}
		plen, n := binary.Uvarint(msg[1:])
		if n <= 0 || uint64(len(msg)) < uint64(1+n)+plen {
			return 0, fmt.Errorf("grpc: chunk length less than payload length")
		}
		g.buf = msg[1+n : 1+n+int(plen)]
	}
	n := copy(p, g.buf)
	g.buf = g.buf[n:]
	return n, nil
}

// grpcBodyWriter wraps every write as one gRPC message and flushes so each
// lands as its own DATA frame.
type grpcBodyWriter struct {
	w io.Writer
	f http.Flusher
}

func (g *grpcBodyWriter) Write(p []byte) (int, error) {
	var vi [binary.MaxVarintLen64]byte
	n := binary.PutUvarint(vi[:], uint64(len(p)))
	out := make([]byte, 0, 6+n+len(p))
	out = append(out, 0)
	var ml [4]byte
	binary.BigEndian.PutUint32(ml[:], uint32(1+n+len(p)))
	out = append(out, ml[:]...)
	out = append(out, 0x0a)
	out = append(out, vi[:n]...)
	out = append(out, p...)
	if _, err := g.w.Write(out); err != nil {
		return 0, err
	}
	g.f.Flush()
	return len(p), nil
}

// flushWriter keeps plain-h2 responses per-write flushed like the CONNECT
// relay's upstream pump — a buffered write would coalesce into late DATA.
type flushWriter struct {
	w http.ResponseWriter
}

func (f flushWriter) Write(p []byte) (int, error) {
	n, err := f.w.Write(p)
	f.w.(http.Flusher).Flush()
	return n, err
}

// The h2 session server: TLS with the self-signed cert (ALPN `h2`), one
// `PUT`/`POST` stream per member conn, vmess or vless codec underneath.
func serveVmessH2(port string, uuidStr string, tlsCertPath string, grpcMode bool, vless bool) error {
	uuidBytes, err := parseUUID(uuidStr)
	if err != nil {
		return err
	}
	name := "vmess-h2.test"
	if vless {
		name = "vless-h2.test"
	}
	cert, der, err := selfSignedCert(name)
	if err != nil {
		return err
	}
	if tlsCertPath != "" {
		if err := os.WriteFile(tlsCertPath, der, 0o600); err != nil {
			return err
		}
	}
	ln, err := net.Listen("tcp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	h2s := &http2.Server{}
	tlsCfg := &tls.Config{
		Certificates: []tls.Certificate{cert},
		NextProtos:   []string{"h2"},
	}
	mode := "h2"
	if grpcMode {
		mode = "grpc"
	}
	kind := "vmess"
	if vless {
		kind = "vless"
	}
	fmt.Printf("listening %s %s obfs=%s (cert %s)\n", ln.Addr(), kind, mode, name)
	handler := http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		want := http.MethodPut
		if grpcMode {
			want = http.MethodPost
		}
		if r.Method != want {
			w.WriteHeader(405)
			return
		}
		var rd io.Reader = r.Body
		var wr io.Writer = flushWriter{w}
		if grpcMode {
			rd = &grpcBodyReader{r: r.Body}
			wr = &grpcBodyWriter{w: w, f: w.(http.Flusher)}
		}
		w.WriteHeader(200)
		w.(http.Flusher).Flush()
		rw := rwc{rd, wr, r.Body}
		if vless {
			vlessQuicHandle(rw, uuidBytes)
		} else {
			vmessQuicHandle(rw, uuidBytes)
		}
	})
	for {
		conn, err := ln.Accept()
		if err != nil {
			return err
		}
		go func() {
			tc := tls.Server(conn, tlsCfg)
			if err := tc.Handshake(); err != nil {
				fmt.Printf("vmess-h2: tls handshake: %v\n", err)
				conn.Close()
				return
			}
			fmt.Printf("vmess-h2: conn alpn=%q\n", tc.ConnectionState().NegotiatedProtocol)
			h2s.ServeConn(tc, &http2.ServeConnOpts{Handler: handler})
			fmt.Printf("vmess-h2: conn closed\n")
		}()
	}
}

func main() {
	relay := false
	trojan := false
	dns := false
	dot := false
	doh := false
	dohH1 := false
	gfwpress := false
	gfwPass := "gfw-press"
	gost := false
	http2mode := false
	snell := false
	snellVersion := 4
	snellPSK := "snell-psk"
	snellMode := "shaped"
	vmessQuic := false
	vlessQuic := false
	vmessH2 := false
	vmessGrpc := false
	vlessH2 := false
	vlessGrpc := false
	vmessUUID := ""
	snellReuse := false
	snellObfs := ""
	snellUDP := false
	ssUDP := false
	udpEcho := false
	udpAssoc := false
	origin := false
	eof := false
	socks5 := false
	httpConnect := false
	trojanObfs := ""
	ssObfs := ""
	socksUser := ""
	socksPass := ""
	brook := false
	brookPass := "brook-psk"
	brookObfs := ""
	wg := false
	awgConf := ""
	wgPriv := ""
	wgPeerPub := ""
	wgIP := "10.99.0.1"
	wgDNSName := ""
	sshMode := false
	sshUser := "alice"
	sshPass := "secret"
	sshPubFile := ""
	sshGW := ""
	masque := false
	masqueH2 := false
	masqueIP := "10.66.0.1"
	masqueDNS := ""
	sudokuMode := false
	sudokuMux := false
	sudokuKey := "sudoku-interop-key"
	sudokuMethod := "chacha20-poly1305"
	sudokuTable := "prefer_entropy"
	sudokuCustom := ""
	sudokuPure := true
	sudokuMask := "off"
	sudokuPathRoot := ""
	sudokuPadMin := 10
	sudokuPadMax := 30
	kcptunMode := false
	kcpCfg := defaultKcpPeerCfg()
	vlessEncAuth := ""
	vlessEncAEAD := "aes"
	tlsCertPath := ""
	args := os.Args[1:]
	// Standalone certificate mint: `-mint-cert host cert.pem key.pem ca.der`
	// writes the PEM chain, PEM key, and CA DER a pinning client loads, then
	// exits. sing-box and other PEM-file peers need files, not a running node.
	if len(args) >= 5 && args[0] == "-mint-cert" {
		cert, caDer, err := selfSignedCert(args[1])
		if err != nil {
			fmt.Fprintln(os.Stderr, "mint-cert:", err)
			os.Exit(1)
		}
		var chain []byte
		for _, der := range cert.Certificate {
			chain = append(chain, pem.EncodeToMemory(&pem.Block{Type: "CERTIFICATE", Bytes: der})...)
		}
		keyDer, err := x509.MarshalECPrivateKey(cert.PrivateKey.(*ecdsa.PrivateKey))
		if err != nil {
			fmt.Fprintln(os.Stderr, "mint-cert key:", err)
			os.Exit(1)
		}
		if err := os.WriteFile(args[2], chain, 0o600); err != nil {
			fmt.Fprintln(os.Stderr, "mint-cert cert:", err)
			os.Exit(1)
		}
		if err := os.WriteFile(args[3], pem.EncodeToMemory(&pem.Block{Type: "EC PRIVATE KEY", Bytes: keyDer}), 0o600); err != nil {
			fmt.Fprintln(os.Stderr, "mint-cert key:", err)
			os.Exit(1)
		}
		if err := os.WriteFile(args[4], caDer, 0o600); err != nil {
			fmt.Fprintln(os.Stderr, "mint-cert ca:", err)
			os.Exit(1)
		}
		return
	}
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
		case "-trojan-obfs":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-trojan-obfs needs a value")
				os.Exit(2)
			}
			trojanObfs = args[1]
			args = args[1:]
		case "-ss-obfs":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-ss-obfs needs a value")
				os.Exit(2)
			}
			ssObfs = args[1]
			args = args[1:]
		case "-dns":
			dns = true
		case "-dot":
			dot = true
		case "-doh":
			doh = true
		case "-doh-h1":
			dohH1 = true
		case "-gfwpress":
			gfwpress = true
		case "-gost":
			gost = true
		case "-http2":
			http2mode = true
		case "-gfw-pass":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-gfw-pass needs a value")
				os.Exit(2)
			}
			gfwPass = args[1]
			args = args[1:]
		case "-snell":
			snell = true
		case "-snell-version":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-snell-version needs a value")
				os.Exit(2)
			}
			n, err := strconv.Atoi(args[1])
			if err != nil || n < 1 {
				fmt.Fprintln(os.Stderr, "-snell-version needs a positive integer")
				os.Exit(2)
			}
			snellVersion = n
			args = args[1:]
		case "-snell-psk":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-snell-psk needs a value")
				os.Exit(2)
			}
			snellPSK = args[1]
			args = args[1:]
		case "-snell-mode":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-snell-mode needs a value")
				os.Exit(2)
			}
			snellMode = args[1]
			args = args[1:]
		case "-snell-reuse":
			snellReuse = true
		case "-vmess-quic":
			vmessQuic = true
		case "-vless-quic":
			vlessQuic = true
		case "-vless-enc":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-vless-enc needs an auth mode (native|xorpub|random)")
				os.Exit(2)
			}
			vlessEncAuth = args[1]
			args = args[1:]
		case "-vless-enc-aead":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-vless-enc-aead needs aes|chacha")
				os.Exit(2)
			}
			vlessEncAEAD = args[1]
			args = args[1:]
		case "-vmess-h2":
			vmessH2 = true
		case "-vmess-grpc":
			vmessGrpc = true
		case "-vless-h2":
			vlessH2 = true
		case "-vless-grpc":
			vlessGrpc = true
		case "-vmess-uuid":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-vmess-uuid needs a value")
				os.Exit(2)
			}
			vmessUUID = args[1]
			args = args[1:]
		case "-snell-obfs":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-snell-obfs needs a value")
				os.Exit(2)
			}
			snellObfs = args[1]
			args = args[1:]
		case "-snell-udp":
			snellUDP = true
		case "-ss-udp":
			ssUDP = true
		case "-udp-echo":
			udpEcho = true
		case "-udp-assoc":
			udpAssoc = true
		case "-relay":
			relay = true
		case "-origin":
			origin = true
		case "-socks5":
			socks5 = true
		case "-http-connect":
			httpConnect = true
		case "-socks5-user":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-socks5-user needs a value")
				os.Exit(2)
			}
			socksUser = args[1]
			args = args[1:]
		case "-socks5-pass":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-socks5-pass needs a value")
				os.Exit(2)
			}
			socksPass = args[1]
			args = args[1:]
		case "-brook":
			brook = true
		case "-brook-pass":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-brook-pass needs a value")
				os.Exit(2)
			}
			brookPass = args[1]
			args = args[1:]
		case "-brook-obfs":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-brook-obfs needs a value")
				os.Exit(2)
			}
			brookObfs = args[1]
			args = args[1:]
		case "-wg":
			wg = true
		case "-awg":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-awg needs a value")
				os.Exit(2)
			}
			awgConf = args[1]
			args = args[1:]
			wg = true
		case "-wg-priv":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-wg-priv needs a value")
				os.Exit(2)
			}
			wgPriv = args[1]
			args = args[1:]
		case "-wg-pub":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-wg-pub needs a value")
				os.Exit(2)
			}
			wgPeerPub = args[1]
			args = args[1:]
		case "-wg-ip":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-wg-ip needs a value")
				os.Exit(2)
			}
			wgIP = args[1]
			args = args[1:]
		case "-wg-dns-name":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-wg-dns-name needs a value")
				os.Exit(2)
			}
			wgDNSName = args[1]
			args = args[1:]
		case "-ssh":
			sshMode = true
		case "-ssh-user":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-ssh-user needs a value")
				os.Exit(2)
			}
			sshUser = args[1]
			args = args[1:]
		case "-ssh-pass":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-ssh-pass needs a value")
				os.Exit(2)
			}
			sshPass = args[1]
			args = args[1:]
		case "-ssh-pub":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-ssh-pub needs a value")
				os.Exit(2)
			}
			sshPubFile = args[1]
			args = args[1:]
		case "-ssh-gw":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-ssh-gw needs a value")
				os.Exit(2)
			}
			sshGW = args[1]
			args = args[1:]
		case "-masque":
			masque = true
		case "-masque-h2":
			masqueH2 = true
		case "-masque-ip":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-masque-ip needs a value")
				os.Exit(2)
			}
			masqueIP = args[1]
			args = args[1:]
		case "-masque-dns-name":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-masque-dns-name needs a value")
				os.Exit(2)
			}
			masqueDNS = args[1]
			args = args[1:]
		case "-sudoku":
			sudokuMode = true
		case "-sudoku-mux":
			sudokuMux = true
		case "-sudoku-key":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-sudoku-key needs a value")
				os.Exit(2)
			}
			sudokuKey = args[1]
			args = args[1:]
		case "-sudoku-method":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-sudoku-method needs a value")
				os.Exit(2)
			}
			sudokuMethod = args[1]
			args = args[1:]
		case "-sudoku-table":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-sudoku-table needs a value")
				os.Exit(2)
			}
			sudokuTable = args[1]
			args = args[1:]
		case "-sudoku-custom":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-sudoku-custom needs a value")
				os.Exit(2)
			}
			sudokuCustom = args[1]
			args = args[1:]
		case "-sudoku-pure":
			sudokuPure = true
		case "-sudoku-packed":
			sudokuPure = false
		case "-sudoku-mask":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-sudoku-mask needs a value")
				os.Exit(2)
			}
			sudokuMask = args[1]
			args = args[1:]
		case "-sudoku-pathroot":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-sudoku-pathroot needs a value")
				os.Exit(2)
			}
			sudokuPathRoot = args[1]
			args = args[1:]
		case "-sudoku-padmin":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-sudoku-padmin needs a value")
				os.Exit(2)
			}
			n, err := strconv.Atoi(args[1])
			if err != nil {
				fmt.Fprintln(os.Stderr, "-sudoku-padmin needs an integer")
				os.Exit(2)
			}
			sudokuPadMin = n
			args = args[1:]
		case "-sudoku-padmax":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-sudoku-padmax needs a value")
				os.Exit(2)
			}
			n, err := strconv.Atoi(args[1])
			if err != nil {
				fmt.Fprintln(os.Stderr, "-sudoku-padmax needs an integer")
				os.Exit(2)
			}
			sudokuPadMax = n
			args = args[1:]
		case "-kcptun":
			kcptunMode = true
		case "-kcp-crypt":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-kcp-crypt needs a value")
				os.Exit(2)
			}
			kcpCfg.crypt = args[1]
			args = args[1:]
		case "-kcp-key":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-kcp-key needs a value")
				os.Exit(2)
			}
			kcpCfg.key = args[1]
			args = args[1:]
		case "-kcp-mode":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-kcp-mode needs a value")
				os.Exit(2)
			}
			kcpCfg.mode = args[1]
			args = args[1:]
		case "-kcp-shard":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-kcp-shard needs a value")
				os.Exit(2)
			}
			if n, err := fmt.Sscanf(args[1], "%d,%d", &kcpCfg.dshard, &kcpCfg.pshard); err != nil || n != 2 {
				fmt.Fprintln(os.Stderr, "-kcp-shard needs <data>,<parity>")
				os.Exit(2)
			}
			args = args[1:]
		case "-kcp-mtu":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-kcp-mtu needs a value")
				os.Exit(2)
			}
			n, err := strconv.Atoi(args[1])
			if err != nil {
				fmt.Fprintln(os.Stderr, "-kcp-mtu needs an integer")
				os.Exit(2)
			}
			kcpCfg.mtu = n
			args = args[1:]
		case "-kcp-wnd":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-kcp-wnd needs a value")
				os.Exit(2)
			}
			if n, err := fmt.Sscanf(args[1], "%d,%d", &kcpCfg.sndwnd, &kcpCfg.rcvwnd); err != nil || n != 2 {
				fmt.Fprintln(os.Stderr, "-kcp-wnd needs <snd>,<rcv>")
				os.Exit(2)
			}
			args = args[1:]
		case "-kcp-comp":
			kcpCfg.nocomp = false
		case "-kcp-smuxver":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-kcp-smuxver needs a value")
				os.Exit(2)
			}
			n, err := strconv.Atoi(args[1])
			if err != nil {
				fmt.Fprintln(os.Stderr, "-kcp-smuxver needs an integer")
				os.Exit(2)
			}
			kcpCfg.smuxver = n
			args = args[1:]
		case "-eof":
			eof = true
		case "-first-record-len":
			if len(args) < 2 {
				fmt.Fprintln(os.Stderr, "-first-record-len needs a value")
				os.Exit(2)
			}
			n, err := strconv.ParseInt(args[1], 0, 32)
			if err != nil || n < 0 {
				fmt.Fprintln(os.Stderr, "-first-record-len needs a non-negative integer")
				os.Exit(2)
			}
			firstRecordLen = int(n)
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
	if kcptunMode {
		if len(args) != 1 {
			fmt.Fprintln(os.Stderr, "usage: interop-peer -kcptun <port>")
			os.Exit(2)
		}
		if err := serveKcptun(args[0], kcpCfg); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if udpAssoc {
		if len(args) != 2 {
			fmt.Fprintln(os.Stderr, "usage: ss_server -udp-assoc <proxy host:port> <dst host:port>")
			os.Exit(2)
		}
		if err := udpAssociate(args[0], args[1]); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if len(args) != 1 {
		fmt.Fprintln(os.Stderr, "usage: ss_server [-relay] [-method <name>] [-trojan] [-dns] [-ss-udp] [-udp-echo] <port>")
		os.Exit(2)
	}
	if ssUDP {
		if err := serveSSUDP(args[0], evpBytesToKey(password, keyLen)); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if udpEcho {
		if err := serveUDPEcho(args[0]); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	// A DNS node stands in for an upstream resolver. It serves the same port over UDP
	// and TCP, which is what a real resolver does and what lets a caller's readiness
	// check be a connection rather than a guess.
	if dns {
		if err := serveDNS(args[0]); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if dot {
		if err := serveDoT(args[0], tlsCertPath); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if doh || dohH1 {
		if err := serveDoH(args[0], tlsCertPath, dohH1); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if gfwpress {
		if err := serveGfwPress(args[0], gfwPass); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if gost {
		if err := serveGost(args[0]); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if http2mode {
		if err := serveHttp2(args[0]); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if vmessQuic {
		if err := serveVmessQuic(args[0], vmessUUID, tlsCertPath); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if vlessQuic {
		if err := serveVlessQuic(args[0], vmessUUID, tlsCertPath); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if vlessEncAuth != "" {
		if err := serveVlessEnc(args[0], vlessEncAuth, vlessEncAEAD); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if vmessH2 || vmessGrpc || vlessH2 || vlessGrpc {
		if err := serveVmessH2(args[0], vmessUUID, tlsCertPath, vmessGrpc || vlessGrpc, vlessH2 || vlessGrpc); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if snell {
		if err := serveSnell(args[0], snellPSK, snellVersion, snellMode, snellReuse, tlsCertPath, snellObfs); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if snellUDP {
		if err := serveSnellUDP(args[0], snellPSK); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if wg {
		if awgConf != "" {
			if err := serveAmneziaWG(args[0], wgPriv, wgPeerPub, wgIP, wgDNSName, awgConf); err != nil {
				fmt.Fprintln(os.Stderr, err)
				os.Exit(1)
			}
			return
		}
		if err := serveWireGuard(args[0], wgPriv, wgPeerPub, wgIP, wgDNSName); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if masque {
		if err := serveMasqueH3(args[0], masqueIP, masqueDNS); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if masqueH2 {
		if err := serveMasqueH2(args[0], masqueIP, masqueDNS); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if sudokuMode || sudokuMux {
		scfg, err := sudokuPeerConfig(sudokuPeerOpts{
			key:      sudokuKey,
			method:   sudokuMethod,
			table:    sudokuTable,
			custom:   sudokuCustom,
			pure:     sudokuPure,
			mask:     sudokuMask,
			pathRoot: sudokuPathRoot,
			padMin:   sudokuPadMin,
			padMax:   sudokuPadMax,
		})
		if err != nil {
			fmt.Fprintln(os.Stderr, "sudoku:", err)
			os.Exit(1)
		}
		if err := serveSudoku(args[0], scfg, sudokuMux); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if sshMode {
		if err := serveSSH(args[0], sshUser, sshPass, sshPubFile, sshGW); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if brook {
		if err := serveBrook(args[0], brookPass, brookObfs, tlsCertPath); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if origin {
		if err := serveOrigin(args[0]); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if socks5 {
		ln, err := net.Listen("tcp", "127.0.0.1:"+args[0])
		if err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		kind := "socks5"
		if tlsCertPath != "" {
			host := "ssocks5.test"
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
			kind = "ssocks5 over TLS (cert " + host + ")"
		}
		fmt.Printf("listening %s %s\n", ln.Addr(), kind)
		for {
			c, err := ln.Accept()
			if err != nil {
				fmt.Fprintln(os.Stderr, err)
				os.Exit(1)
			}
			go func() {
				if err := socks5Handle(c, socksUser, socksPass); err != nil {
					fmt.Fprintf(os.Stderr, "socks5: %v\n", err)
				}
			}()
		}
	}
	if httpConnect {
		ln, err := net.Listen("tcp", "127.0.0.1:"+args[0])
		if err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		kind := "http-connect"
		if tlsCertPath != "" {
			host := "https-connect.test"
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
			kind = "https-connect over TLS (cert " + host + ")"
		}
		fmt.Printf("listening %s %s\n", ln.Addr(), kind)
		if err := serveHTTPConnect(ln); err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		return
	}
	if eof {
		if err := serveEof(args[0]); err != nil {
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
	if ssObfs != "" {
		kind += " obfs " + ssObfs
	}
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
				switch trojanObfs {
				case "":
					err = trojanHandle(conn, relay)
				case "httpupgrade":
					var br *bufio.Reader
					br, err = httpUpgradeServe(conn)
					if err == nil {
						err = trojanHandle(&bufConn{conn, br}, relay)
					}
				case "websocket":
					var br *bufio.Reader
					br, err = wsUpgradeServe(conn)
					if err == nil {
						err = trojanHandle(&wsConn{Conn: conn, br: br}, relay)
					}
				default:
					err = fmt.Errorf("trojan obfs %q is not implemented by the peer", trojanObfs)
				}
			} else {
				// The obfs layer the client picked: each unwraps its
				// disguise into the stream `handle` expects — salt first,
				// then AEAD records — with the leftover reader preserved.
				switch ssObfs {
				case "", "ssl":
					err = handle(conn, master, relay)
				case "http", "cdn", "h1":
					var br *bufio.Reader
					br, err = httpObfsServe(conn)
					if err == nil {
						c := &prefixConn{
							Conn:   &bufConn{conn, br},
							prefix: []byte("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\n\r\n"),
						}
						err = handle(c, master, relay)
					}
				case "httpupgrade":
					var br *bufio.Reader
					br, err = httpUpgradeServe(conn)
					if err == nil {
						err = handle(&bufConn{conn, br}, master, relay)
					}
				case "tls":
					var c net.Conn
					c, err = tlsObfsServe(conn)
					if err == nil {
						err = handle(c, master, relay)
					}
				case "websocket", "ws", "wss":
					var br *bufio.Reader
					br, err = wsUpgradeServe(conn)
					if err == nil {
						err = handle(&wsConn{Conn: conn, br: br}, master, relay)
					}
				default:
					err = fmt.Errorf("ss obfs %q is not implemented by the peer", ssObfs)
				}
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
func serveDNS(port string) error {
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
	fmt.Printf("listening %s dns (udp and tcp, answering %s)\n", udp.LocalAddr().String(), dnsTestAddress)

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
			// DNS over TCP prefixes the message with its length, which is the one
			// difference from the UDP shape.
			var lenBuf [2]byte
			if _, err := io.ReadFull(conn, lenBuf[:]); err != nil {
				return
			}
			query := make([]byte, int(lenBuf[0])<<8|int(lenBuf[1]))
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

// serveDoT is serveDNS over TLS: the same hand-written answers carried in the
// same two-byte length framing, inside a TLS session that offers ALPN "dot" —
// the RFC 7858 shape a DoT client negotiates.
//
// The certificate is minted per run; when certPath is set its CA DER lands
// there for a pinning client, and a skip-cert-verify client needs nothing at
// all.
func serveDoT(port string, certPath string) error {
	cert, der, err := selfSignedCert("dot.test")
	if err != nil {
		return err
	}
	if certPath != "" {
		if err := os.WriteFile(certPath, der, 0o600); err != nil {
			return err
		}
	}
	ln, err := tls.Listen("tcp", "127.0.0.1:"+port, &tls.Config{
		Certificates: []tls.Certificate{cert},
		NextProtos:   []string{"dot"},
	})
	if err != nil {
		return err
	}
	fmt.Printf("listening %s dot (tls, alpn dot, answering %s)\n", ln.Addr().String(), dnsTestAddress)
	for {
		conn, err := ln.Accept()
		if err != nil {
			return err
		}
		go func(conn net.Conn) {
			defer conn.Close()
			for {
				var lenBuf [2]byte
				if _, err := io.ReadFull(conn, lenBuf[:]); err != nil {
					return
				}
				query := make([]byte, int(lenBuf[0])<<8|int(lenBuf[1]))
				if _, err := io.ReadFull(conn, query); err != nil {
					return
				}
				reply := dnsAnswer(query)
				if reply == nil {
					return
				}
				out := append([]byte{byte(len(reply) >> 8), byte(len(reply))}, reply...)
				if _, err := conn.Write(out); err != nil {
					return
				}
			}
		}(conn)
	}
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

// serveDoH is an independent DNS-over-HTTPS server: TLS with ALPN
// ["h2","http/1.1"] (or http/1.1 alone under -doh-h1), GET ?dns=base64url and
// POST application/dns-message, answering with dnsAnswer so the wire shape is
// decided by Go's net/http — the h2 framing comes from its implementation,
// not this project's.
func serveDoH(port string, certPath string, h1only bool) error {
	cert, der, err := selfSignedCert("shadowcore.test")
	if err != nil {
		return err
	}
	if certPath != "" {
		if err := os.WriteFile(certPath, der, 0o600); err != nil {
			return err
		}
	}
	protos := []string{"h2", "http/1.1"}
	if h1only {
		protos = []string{"http/1.1"}
	}
	mux := http.NewServeMux()
	mux.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
		var query []byte
		switch r.Method {
		case http.MethodGet:
			q := r.URL.Query().Get("dns")
			if q == "" {
				http.Error(w, "missing dns parameter", http.StatusBadRequest)
				return
			}
			query, err = base64.URLEncoding.WithPadding(base64.NoPadding).DecodeString(q)
			if err != nil {
				http.Error(w, "bad dns parameter", http.StatusBadRequest)
				return
			}
		case http.MethodPost:
			var rerr error
			query, rerr = io.ReadAll(r.Body)
			if rerr != nil {
				http.Error(w, "bad body", http.StatusBadRequest)
				return
			}
		default:
			http.Error(w, "method", http.StatusMethodNotAllowed)
			return
		}
		reply := dnsAnswer(query)
		if reply == nil {
			http.Error(w, "not a dns query", http.StatusBadRequest)
			return
		}
		w.Header().Set("Content-Type", "application/dns-message")
		_, _ = w.Write(reply)
		fmt.Printf("doh: %s %s answered (%s)\n", r.Method, r.URL.Path, r.Proto)
	})
	srv := &http.Server{
		Addr:    "127.0.0.1:" + port,
		Handler: mux,
		TLSConfig: &tls.Config{
			Certificates: []tls.Certificate{cert},
			NextProtos:   protos,
		},
	}
	fmt.Printf("listening %s doh (alpn %v)\n", srv.Addr, protos)
	return srv.ListenAndServeTLS("", "")
}

// --- snell -------------------------------------------------------------------
// An independent Snell node for the interop gate, written from the same
// decompiled contract the Rust side implements: v4/v5's AES-128-GCM record
// layer over argon2id(psk, salt=iv), and v3's Shadowsocks stream carrying the
// snell head. The point is that Go's stdlib argon2/AES produces the records —
// none of this project's crypto code runs on this side.

func snell45New(psk string, iv []byte) (cipher.AEAD, error) {
	key := argon2.IDKey([]byte(psk), iv, 3, 8, 1, 32)[:16]
	block, err := aes.NewCipher(key)
	if err != nil {
		return nil, err
	}
	return cipher.NewGCM(block)
}

// snell45ReadRecord consumes one v4/v5 record: a sealed 7-byte header
// `04 00 00 pad:2 len:2`, then `pad` spliced bytes and `len+16` ciphertext.
// len==0&&pad==0 is the FIN. Returns (data, fin, err).
func snell45ReadRecord(r io.Reader, g cipher.AEAD, nonce []byte) ([]byte, bool, error) {
	hdr := make([]byte, 23)
	if _, err := io.ReadFull(r, hdr); err != nil {
		return nil, false, err
	}
	plain, err := g.Open(hdr[:0], nonce, hdr, nil)
	if err != nil {
		return nil, false, fmt.Errorf("snell header: %w", err)
	}
	incNonce(nonce)
	if len(plain) != 7 || plain[0] != 4 {
		return nil, false, fmt.Errorf("snell header magic %x", plain[0])
	}
	pad := int(binary.BigEndian.Uint16(plain[3:5]))
	n := int(binary.BigEndian.Uint16(plain[5:7]))
	if n == 0 {
		if pad != 0 {
			return nil, false, fmt.Errorf("snell empty record with padding")
		}
		return nil, true, nil
	}
	body := make([]byte, pad+n+tagLen)
	if _, err := io.ReadFull(r, body); err != nil {
		return nil, false, err
	}
	lim := pad
	if n+tagLen < lim {
		lim = n + tagLen
	}
	for i := 0; i < lim; i += 2 {
		body[i], body[pad+i] = body[pad+i], body[i]
	}
	data, err := g.Open(body[pad : pad+n+tagLen][:0], nonce, body[pad:pad+n+tagLen], nil)
	if err != nil {
		return nil, false, fmt.Errorf("snell payload: %w", err)
	}
	incNonce(nonce)
	return data, false, nil
}

// snell45WriteRecord emits one record with the given pad length (only the
// first client record pads; the server's all go out unpadded).
func snell45WriteRecord(w io.Writer, g cipher.AEAD, nonce []byte, pad int, data []byte) error {
	hdr := []byte{0x04, 0x00, 0x00, byte(pad >> 8), byte(pad), byte(len(data) >> 8), byte(len(data))}
	if _, err := w.Write(g.Seal(nil, nonce, hdr, nil)); err != nil {
		return err
	}
	incNonce(nonce)
	if len(data) == 0 {
		return nil
	}
	ct := g.Seal(nil, nonce, data, nil)
	incNonce(nonce)
	if pad == 0 {
		_, err := w.Write(ct)
		return err
	}
	padbuf := make([]byte, pad)
	if _, err := rand.Read(padbuf); err != nil {
		return err
	}
	lim := pad
	if len(ct) < lim {
		lim = len(ct)
	}
	for i := 0; i < lim; i += 2 {
		padbuf[i], ct[i] = ct[i], padbuf[i]
	}
	if _, err := w.Write(padbuf); err != nil {
		return err
	}
	_, err := w.Write(ct)
	return err
}

// snellAddr decodes a client UDP address block `[00 04]ip | [00 06]ip6 |
// [len]host` + port. Returns host, port, consumed length.
func snellAddr(b []byte) (string, uint16, int, error) {
	if len(b) < 3 {
		return "", 0, 0, fmt.Errorf("snell addr too short")
	}
	var host string
	var off int
	switch {
	case b[0] == 0x00 && b[1] == 0x04:
		host = net.IP(b[2:6]).String()
		off = 6
	case b[0] == 0x00 && b[1] == 0x06:
		host = net.IP(b[2:18]).String()
		off = 18
	default:
		l := int(b[0])
		if len(b) < 1+l+2 {
			return "", 0, 0, fmt.Errorf("snell host addr too short")
		}
		host = string(b[1 : 1+l])
		off = 1 + l
	}
	if len(b) < off+2 {
		return "", 0, 0, fmt.Errorf("snell addr port missing")
	}
	return host, binary.BigEndian.Uint16(b[off : off+2]), off + 2, nil
}

// snellUDPReplyAddr renders `[4|6][addr][port]` — only IP forms, matching
// the original's dataFromUDPBuffer (hostname replies are not expressible).
func snellUDPReplyAddr(ip net.IP, port uint16) ([]byte, error) {
	if v4 := ip.To4(); v4 != nil {
		out := []byte{0x04}
		out = append(out, v4...)
		return binary.BigEndian.AppendUint16(out, port), nil
	}
	if v6 := ip.To16(); v6 != nil {
		out := []byte{0x06}
		out = append(out, v6...)
		return binary.BigEndian.AppendUint16(out, port), nil
	}
	return nil, fmt.Errorf("snell reply addr not an ip")
}

// serveSnellUDP is the udp=2 server leg the client's QUIC-proxy channel
// speaks to: the first datagram from a source is one sealed v5 record
// `[iv16][sealed(hdr7)][sealed(pt)]` whose plaintext is
// `01 01 00 ‖ hlen ‖ host ‖ port:2BE ‖ payload` — the bind that names the
// target. Every later datagram from that source is the raw payload, and
// upstream replies go back raw: after the bind the channel carries no
// snell crypto at all. Written from the same decompiled contract, on Go's
// stdlib argon2/AES.
func serveSnellUDP(port string, psk string) error {
	addr, err := net.ResolveUDPAddr("udp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	sock, err := net.ListenUDP("udp", addr)
	if err != nil {
		return err
	}
	fmt.Printf("listening %s snell udp relay\n", sock.LocalAddr().String())
	type flow struct{ up *net.UDPConn }
	flows := map[string]flow{}
	buf := make([]byte, 65535)
	for {
		n, src, err := sock.ReadFromUDP(buf)
		if err != nil {
			return err
		}
		pkt := append([]byte(nil), buf[:n]...)
		key := src.String()
		if f, ok := flows[key]; ok {
			if _, err := f.up.Write(pkt); err != nil {
				fmt.Fprintf(os.Stderr, "snell-udp: upstream write: %v\n", err)
			}
			continue
		}
		// Bind packet: `iv16 ‖ sealed(hdr7) ‖ sealed(pt)`. Non-conforming
		// datagrams are dropped — the relay learns a flow only from a
		// well-formed sealed bind.
		if len(pkt) < 16+23+tagLen {
			continue
		}
		g, err := snell45New(psk, pkt[:16])
		if err != nil {
			continue
		}
		nonce := make([]byte, 12)
		hdr, err := g.Open(nil, nonce, pkt[16:39], nil)
		if err != nil {
			continue
		}
		incNonce(nonce)
		if len(hdr) != 7 || hdr[0] != 4 {
			continue
		}
		pad := int(binary.BigEndian.Uint16(hdr[3:5]))
		plen := int(binary.BigEndian.Uint16(hdr[5:7]))
		if pad != 0 || len(pkt) != 39+plen+tagLen {
			continue
		}
		pt, err := g.Open(nil, nonce, pkt[39:], nil)
		if err != nil {
			continue
		}
		// pt = `01 01 00 ‖ hlen ‖ host ‖ port:2BE ‖ payload`.
		if len(pt) < 6 || pt[0] != 0x01 || pt[1] != 0x01 || pt[2] != 0x00 {
			continue
		}
		hl := int(pt[3])
		if len(pt) < 6+hl {
			continue
		}
		host := string(pt[4 : 4+hl])
		dport := int(pt[4+hl])<<8 | int(pt[5+hl])
		payload := pt[6+hl:]
		ra, err := net.ResolveUDPAddr("udp", net.JoinHostPort(host, strconv.Itoa(dport)))
		if err != nil {
			continue
		}
		up, err := net.DialUDP("udp", nil, ra)
		if err != nil {
			continue
		}
		flows[key] = flow{up: up}
		go func(up *net.UDPConn, src *net.UDPAddr) {
			rb := make([]byte, 65535)
			for {
				up.SetReadDeadline(time.Now().Add(120 * time.Second))
				rn, err := up.Read(rb)
				if err != nil {
					return
				}
				if _, err := sock.WriteToUDP(rb[:rn], src); err != nil {
					return
				}
			}
		}(up, src)
		if len(payload) > 0 {
			if _, err := up.Write(payload); err != nil {
				fmt.Fprintf(os.Stderr, "snell-udp: bind payload: %v\n", err)
			}
		}
	}
}

// snellUDPConn is one UDP association inside a snell datagram session: the
// per-record [0x01][addr][payload] frames are forwarded and replies come back
// with the [4|6][addr][port] header.
func snell45UDP(conn net.Conn, in, out cipher.AEAD, rN, wN []byte) error {
	var wmu sync.Mutex
	writeRec := func(pad int, data []byte) error {
		wmu.Lock()
		defer wmu.Unlock()
		return snell45WriteRecord(conn, out, wN, pad, data)
	}
	// Status byte first, as a record.
	if err := writeRec(0, []byte{0}); err != nil {
		return err
	}
	upstreams := map[string]*net.UDPConn{}
	stop := make(chan struct{})
	defer func() {
		close(stop)
		for _, up := range upstreams {
			up.Close()
		}
	}()
	spawn := func(up *net.UDPConn) {
		go func() {
			buf := make([]byte, 0x3FFF)
			for {
				up.SetReadDeadline(time.Now().Add(100 * time.Millisecond))
				n, addr, err := up.ReadFromUDP(buf)
				if n > 0 && err == nil {
					if hdr, herr := snellUDPReplyAddr(addr.IP, uint16(addr.Port)); herr == nil {
						_ = writeRec(0, append(hdr, buf[:n]...))
					}
				}
				if err != nil {
					if ne, ok := err.(net.Error); !ok || !ne.Timeout() {
						return
					}
				}
				select {
				case <-stop:
					return
				default:
				}
			}
		}()
	}
	for {
		rec, fin, err := snell45ReadRecord(conn, in, rN)
		if err != nil {
			return err
		}
		if fin {
			return nil
		}
		if len(rec) < 1 || rec[0] != 0x01 {
			return fmt.Errorf("snell udp frame tag %x", rec[0])
		}
		host, port, off, err := snellAddr(rec[1:])
		if err != nil {
			return err
		}
		key := net.JoinHostPort(host, strconv.Itoa(int(port)))
		up := upstreams[key]
		if up == nil {
			ua, err := net.ResolveUDPAddr("udp", key)
			if err != nil {
				return err
			}
			up, err = net.DialUDP("udp", nil, ua)
			if err != nil {
				return err
			}
			upstreams[key] = up
			spawn(up)
		}
		if _, err := up.Write(rec[1+off:]); err != nil {
			return err
		}
	}
}

// snell45Handle is one v4/v5 connection: read the client IV, the handshake
// record, then per command — CONNECT relays, UDP associates datagrams.
func snell45Handle(conn net.Conn, psk string) error {
	defer conn.Close()
	iv := make([]byte, 16)
	if _, err := io.ReadFull(conn, iv); err != nil {
		return err
	}
	in, err := snell45New(psk, iv)
	if err != nil {
		return err
	}
	rN := make([]byte, 12)
	outIV := make([]byte, 16)
	if _, err := rand.Read(outIV); err != nil {
		return err
	}
	out, err := snell45New(psk, outIV)
	if err != nil {
		return err
	}
	wN := make([]byte, 12)
	if _, err := conn.Write(outIV); err != nil {
		return err
	}
	rec, fin, err := snell45ReadRecord(conn, in, rN)
	if err != nil {
		return err
	}
	if fin || len(rec) < 3 || rec[0] != 0x01 || rec[2] != 0x00 {
		return fmt.Errorf("snell: bad handshake %x", rec)
	}
	cmd := rec[1]
	if cmd == 6 {
		return snell45UDP(conn, in, out, rN, wN)
	}
	if cmd != 1 && cmd != 5 {
		return fmt.Errorf("snell: unsupported cmd %d", cmd)
	}
	// [hlen][host][port]
	if len(rec) < 4 {
		return fmt.Errorf("snell: short connect head")
	}
	hlen := int(rec[3])
	if len(rec) < 4+hlen+2 {
		return fmt.Errorf("snell: short connect addr")
	}
	host := string(rec[4 : 4+hlen])
	port := binary.BigEndian.Uint16(rec[4+hlen : 4+hlen+2])
	up, err := net.Dial("tcp", net.JoinHostPort(host, strconv.Itoa(int(port))))
	if err != nil {
		// A nonzero status byte plus a reason: the refusal form.
		msg := append([]byte{1, byte(len(err.Error()))}, err.Error()...)
		return snell45WriteRecord(conn, out, wN, 0, msg)
	}
	defer up.Close()
	fmt.Printf("snell connect %s:%d\n", host, port)
	if err := snell45WriteRecord(conn, out, wN, 0, []byte{0}); err != nil {
		return err
	}
	done := make(chan struct{})
	go func() {
		defer close(done)
		buf := make([]byte, 0x3FFF)
		for {
			n, err := up.Read(buf)
			if n > 0 {
				if werr := snell45WriteRecord(conn, out, wN, 0, buf[:n]); werr != nil {
					return
				}
			}
			if err != nil {
				// Target ended: the FIN record.
				_ = snell45WriteRecord(conn, out, wN, 0, nil)
				return
			}
		}
	}()
	for {
		rec, fin, err := snell45ReadRecord(conn, in, rN)
		if err != nil {
			return err
		}
		if fin {
			if tc, ok := up.(*net.TCPConn); ok {
				tc.CloseWrite()
			}
			<-done
			return nil
		}
		if _, err := up.Write(rec); err != nil {
			return err
		}
	}
}

// snell3Handle is the v1-3 form: a Shadowsocks stream whose first record is
// the snell head, then the same status byte and relay. Reuses the SS crypto
// so the leg exercises a different cipher path than v4/v5.
func snell3Handle(conn net.Conn, master []byte) error {
	defer conn.Close()
	salt := make([]byte, keyLen)
	if _, err := io.ReadFull(conn, salt); err != nil {
		return err
	}
	rAEAD, err := newAEAD(hkdfSHA1(master, salt, "ss-subkey", keyLen))
	if err != nil {
		return err
	}
	rNonce := make([]byte, rAEAD.NonceSize())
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
	head, err := readRecord(conn, rAEAD, rNonce)
	if err != nil {
		return err
	}
	if len(head) < 3 || head[0] != 0x01 || head[2] != 0x00 {
		return fmt.Errorf("snell3: bad handshake %x", head)
	}
	if head[1] == 6 {
		return snell3UDP(conn, rAEAD, wAEAD, rNonce, wNonce)
	}
	if head[1] != 1 && head[1] != 5 {
		return fmt.Errorf("snell3: unsupported cmd %d", head[1])
	}
	if len(head) < 4 {
		return fmt.Errorf("snell3: short connect head")
	}
	hlen := int(head[3])
	if len(head) < 4+hlen+2 {
		return fmt.Errorf("snell3: short connect addr")
	}
	host := string(head[4 : 4+hlen])
	port := binary.BigEndian.Uint16(head[4+hlen : 4+hlen+2])
	up, err := net.Dial("tcp", net.JoinHostPort(host, strconv.Itoa(int(port))))
	if err != nil {
		msg := append([]byte{1, byte(len(err.Error()))}, err.Error()...)
		return writeRecord(conn, wAEAD, wNonce, msg)
	}
	defer up.Close()
	fmt.Printf("snell3 connect %s:%d\n", host, port)
	if err := writeRecord(conn, wAEAD, wNonce, []byte{0}); err != nil {
		return err
	}
	done := make(chan struct{})
	go func() {
		defer close(done)
		buf := make([]byte, 0x3FFF)
		for {
			n, err := up.Read(buf)
			if n > 0 {
				if werr := writeRecord(conn, wAEAD, wNonce, buf[:n]); werr != nil {
					return
				}
			}
			if err != nil {
				_ = writeRecord(conn, wAEAD, wNonce, nil)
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
			<-done
			return nil
		}
		if err != nil {
			return err
		}
		if _, err := up.Write(payload); err != nil {
			return err
		}
	}
}

func snell3UDP(conn net.Conn, rAEAD, wAEAD cipher.AEAD, rNonce, wNonce []byte) error {
	if err := writeRecord(conn, wAEAD, wNonce, []byte{0}); err != nil {
		return err
	}
	upstreams := map[string]*net.UDPConn{}
	defer func() {
		for _, up := range upstreams {
			up.Close()
		}
	}()
	type reply struct {
		hdr []byte
		buf []byte
	}
	replies := make(chan reply, 64)
	done := make(chan struct{})
	defer close(done)
	get := func(key string) (*net.UDPConn, error) {
		if up := upstreams[key]; up != nil {
			return up, nil
		}
		ua, err := net.ResolveUDPAddr("udp", key)
		if err != nil {
			return nil, err
		}
		up, err := net.DialUDP("udp", nil, ua)
		if err != nil {
			return nil, err
		}
		upstreams[key] = up
		go func() {
			buf := make([]byte, 0x3FFF)
			for {
				n, addr, err := up.ReadFromUDP(buf)
				if n > 0 && err == nil {
					if hdr, herr := snellUDPReplyAddr(addr.IP, uint16(addr.Port)); herr == nil {
						select {
						case replies <- reply{hdr, append([]byte{}, buf[:n]...)}:
						case <-done:
							return
						}
					}
				}
				if err != nil {
					return
				}
			}
		}()
		return up, nil
	}
	for {
		select {
		case rp := <-replies:
			if err := writeRecord(conn, wAEAD, wNonce, append(rp.hdr, rp.buf...)); err != nil {
				return err
			}
		default:
		}
		conn.SetReadDeadline(time.Now().Add(50 * time.Millisecond))
		rec, err := readRecord(conn, rAEAD, rNonce)
		conn.SetReadDeadline(time.Time{})
		if err == io.EOF {
			return nil
		}
		if err != nil {
			if ne, ok := err.(net.Error); ok && ne.Timeout() {
				continue
			}
			return err
		}
		if len(rec) < 1 || rec[0] != 0x01 {
			return fmt.Errorf("snell3 udp frame tag %x", rec[0])
		}
		host, port, off, err := snellAddr(rec[1:])
		if err != nil {
			return err
		}
		up, err := get(net.JoinHostPort(host, strconv.Itoa(int(port))))
		if err != nil {
			return err
		}
		if _, err := up.Write(rec[1+off:]); err != nil {
			return err
		}
	}
}

// --- snell v6 unsafe-raw ---------------------------------------------------
// `v6Mode=2`: the [04 00 00 pad:2 len:2] record frame with a plaintext body.
// The original marks keys-ready at ctor for this mode, so no IV precedes the
// first record and nothing is ever sealed - the shape survives, the crypto
// does not.

func snell6rawRead(r io.Reader) ([]byte, bool, error) {
	hdr := make([]byte, 7)
	if _, err := io.ReadFull(r, hdr); err != nil {
		return nil, false, err
	}
	if hdr[0] != 0x04 {
		return nil, false, fmt.Errorf("snell6: bad record magic %x", hdr[0])
	}
	pad := int(binary.BigEndian.Uint16(hdr[3:5]))
	n := int(binary.BigEndian.Uint16(hdr[5:7]))
	if n == 0 {
		if pad != 0 {
			return nil, false, fmt.Errorf("snell6: empty record with padding")
		}
		return nil, true, nil
	}
	if pad > 0 {
		if _, err := io.CopyN(io.Discard, r, int64(pad)); err != nil {
			return nil, false, err
		}
	}
	data := make([]byte, n)
	if _, err := io.ReadFull(r, data); err != nil {
		return nil, false, err
	}
	return data, false, nil
}

func snell6rawWrite(w io.Writer, data []byte) error {
	out := []byte{0x04, 0x00, 0x00, 0x00, 0x00, byte(len(data) >> 8), byte(len(data))}
	out = append(out, data...)
	_, err := w.Write(out)
	return err
}

func snell6rawUDP(conn net.Conn) error {
	if err := snell6rawWrite(conn, []byte{0}); err != nil {
		return err
	}
	upstreams := map[string]*net.UDPConn{}
	stop := make(chan struct{})
	defer func() {
		close(stop)
		for _, up := range upstreams {
			up.Close()
		}
	}()
	var wmu sync.Mutex
	writeRec := func(data []byte) error {
		wmu.Lock()
		defer wmu.Unlock()
		return snell6rawWrite(conn, data)
	}
	spawn := func(up *net.UDPConn) {
		go func() {
			buf := make([]byte, 0x3FFF)
			for {
				up.SetReadDeadline(time.Now().Add(100 * time.Millisecond))
				n, addr, err := up.ReadFromUDP(buf)
				if n > 0 && err == nil {
					if hdr, herr := snellUDPReplyAddr(addr.IP, uint16(addr.Port)); herr == nil {
						_ = writeRec(append(hdr, buf[:n]...))
					}
				}
				if err != nil {
					if ne, ok := err.(net.Error); !ok || !ne.Timeout() {
						return
					}
				}
				select {
				case <-stop:
					return
				default:
				}
			}
		}()
	}
	for {
		rec, fin, err := snell6rawRead(conn)
		if err != nil {
			return err
		}
		if fin {
			return nil
		}
		if len(rec) < 1 || rec[0] != 0x01 {
			return fmt.Errorf("snell6 udp frame tag %x", rec[0])
		}
		host, port, off, err := snellAddr(rec[1:])
		if err != nil {
			return err
		}
		key := net.JoinHostPort(host, strconv.Itoa(int(port)))
		up := upstreams[key]
		if up == nil {
			ua, err := net.ResolveUDPAddr("udp", key)
			if err != nil {
				return err
			}
			up, err = net.DialUDP("udp", nil, ua)
			if err != nil {
				return err
			}
			upstreams[key] = up
			spawn(up)
		}
		if _, err := up.Write(rec[1+off:]); err != nil {
			return err
		}
	}
}

func snell6rawHandle(conn net.Conn) error {
	defer conn.Close()
	rec, fin, err := snell6rawRead(conn)
	if err != nil {
		return err
	}
	if fin || len(rec) < 3 || rec[0] != 0x01 || rec[2] != 0x00 {
		return fmt.Errorf("snell6: bad handshake %x", rec)
	}
	if rec[1] == 6 {
		return snell6rawUDP(conn)
	}
	if rec[1] != 1 && rec[1] != 5 {
		return fmt.Errorf("snell6: unsupported cmd %d", rec[1])
	}
	if len(rec) < 4 {
		return fmt.Errorf("snell6: short connect head")
	}
	hlen := int(rec[3])
	if len(rec) < 4+hlen+2 {
		return fmt.Errorf("snell6: short connect addr")
	}
	host := string(rec[4 : 4+hlen])
	port := binary.BigEndian.Uint16(rec[4+hlen : 4+hlen+2])
	up, err := net.Dial("tcp", net.JoinHostPort(host, strconv.Itoa(int(port))))
	if err != nil {
		msg := append([]byte{1, byte(len(err.Error()))}, err.Error()...)
		return snell6rawWrite(conn, msg)
	}
	defer up.Close()
	fmt.Printf("snell6raw connect %s:%d\n", host, port)
	if err := snell6rawWrite(conn, []byte{0}); err != nil {
		return err
	}
	done := make(chan struct{})
	go func() {
		defer close(done)
		buf := make([]byte, 0x3FFF)
		for {
			n, err := up.Read(buf)
			if n > 0 {
				if werr := snell6rawWrite(conn, buf[:n]); werr != nil {
					return
				}
			}
			if err != nil {
				_ = snell6rawWrite(conn, nil)
				return
			}
		}
	}()
	for {
		rec, fin, err := snell6rawRead(conn)
		if err != nil {
			return err
		}
		if fin {
			if tc, ok := up.(*net.TCPConn); ok {
				tc.CloseWrite()
			}
			<-done
			return nil
		}
		if _, err := up.Write(rec); err != nil {
			return err
		}
	}
}

// --- snell v6 shaped ------------------------------------------------------
// `v6Mode=0`: every distribution on the wire is psk-seeded, so both peers
// derive the same shape from BLAKE2b(magic ‖ psk). Numeric helpers are the
// splitmix64 family the original inlines — ported from the decompile, not
// shared with the kernel.

var v6Magic24 = []byte{
	0x8d, 0x41, 0xa7, 0x13, 0x5c, 0xe2, 0x09, 0xbb, 0x70, 0x2f, 0xd6, 0x94,
	0x33, 0x18, 0xc0, 0x6e, 0x4a, 0x91, 0x25, 0xfd, 0xb8, 0x03, 0x77, 0xac,
}

func sm64(z uint64) uint64 {
	z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9
	z = (z ^ (z >> 27)) * 0x94D049BB133111EB
	return z ^ (z >> 31)
}

func pm64(z uint64) uint64 {
	z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9
	return (z ^ (z >> 27)) * 0x94D049BB133111EB
}

func fold32(v uint64) uint64 {
	w := v ^ (v >> 31)
	return (w >> 32) ^ (v & 0xFFFFFFFF) ^ ((v >> 31) & 0xFFFFFFFF)
}

func hilox(v uint64) uint64 {
	return (v >> 32) ^ (v & 0xFFFFFFFF)
}

func ror64(x uint64, k uint) uint64 {
	return (x >> k) | (x << (64 - k))
}

func seedChain(s *[4]uint64) uint64 {
	return s[0] ^ (s[1] - 0x61C8864680B583EB) ^ ror64(s[2], 47) ^ ror64(s[3], 11)
}

func v6SeedKey(s *[4]uint64, k uint32) uint64 {
	var c uint64
	switch k {
	case 0:
		c = 0xFE083524FCA3AEE8
	case 2:
		c = 0x479529B950F6D25A
	case 3:
		c = 0xDF00AF199FFE5AFC
	case 5:
		c = 0x54E24BE212D29D20
	case 16:
		c = 0x6A6A436FF5DBE789
	case 21:
		c = 0x346D3461507DC6E
	case 28:
		c = 0x31F159AD5F5F6A03
	default:
		c = 0xA0761D6478BD642F
	}
	return sm64(c ^ (0xD6E8FEB86659FD93 * uint64(k)) ^ seedChain(s))
}

func hIdx(a2 uint32) uint32 {
	switch {
	case a2 <= 13:
		return 5
	case a2 == 14 || a2 == 15 || a2 == 33 || a2 == 34:
		return 0
	case a2 >= 16 && a2 <= 20:
		return 16
	case a2 >= 21 && a2 <= 26:
		return 21
	case a2 == 27:
		return 5
	default:
		return 28
	}
}

func v6H(s *[4]uint64, a2, a3, a4 uint32) uint64 {
	v := (0x589965CC75374CC3*uint64(a3) + 0x33A213EC50FFE2E9) ^
		(0x9E3779B97F4A7C15 * uint64(a2)) ^
		(0xE7037ED1A0B428DB*uint64(a4) - 0x70C6F8084D47F3CB) ^
		v6SeedKey(s, hIdx(a2))
	return fold32(pm64(v))
}

type v6Shape struct {
	nPerm, lo2, range2             uint16
	perm16                         [16]uint16
	mask16                         [16]byte
	f0, f1, f2, f3, f4, f5, f6, f7 uint16
	tableA, tableB                 [8]uint16
	g0, g1, g2, g3, g4, g5         byte
	k16, k86                       uint64
	seed                           [4]uint64
}

func v6Derive(psk string) *v6Shape {
	h, err := blake2b.New(32, nil)
	if err != nil {
		panic(err)
	}
	h.Write(v6Magic24)
	h.Write([]byte(psk))
	h32 := h.Sum(nil)
	var s [4]uint64
	for i := 0; i < 4; i++ {
		s[i] = binary.LittleEndian.Uint64(h32[i*8:])
	}
	sh := &v6Shape{seed: s}
	rounds := (v6H(&s, 17, 20903, 0) & 3) + 1
	v47 := v6H(&s, 18, 20903, 0) % 0xEB
	v48 := uint16(v6H(&s, 14, 28755, 0)%0x51 + 16)
	v50 := uint16(min64(v6H(&s, 15, 28755, 0)%0x91+uint64(v48)+16, 128))
	if v48 >= v50 {
		v48 = v50
	}
	sh.nPerm = v48 + uint16(v6H(&s, 33, 28755, 0)%uint64(v50-v48+1)) + 16
	v52 := uint16(v6H(&s, 14, 0, 0)%0x49 + 8)
	v53 := uint16(min64(v6H(&s, 15, 0, 0)%0x91+uint64(v52)+16, 128))
	if v52 < v53 {
		sh.lo2 = v52
	} else {
		sh.lo2 = v53
	}
	sh.range2 = v53 - sh.lo2 + 1
	k3 := v6SeedKey(&s, 3)
	sh.k16 = v6SeedKey(&s, 16)

	perm := make([]uint16, sh.nPerm)
	for i := range perm {
		perm[i] = uint16(i)
	}
	for r := uint64(0); r < rounds; r++ {
		weyl := uint64(0x33A213EC50FFE2E9)
		for i := uint64(0); i < uint64(sh.nPerm); i++ {
			x := (0x5DA11690892BFE12 - 0x18FC812E5F4BD725*r) ^ weyl ^ k3 ^ 0xDAA66D2C7DDF743F
			j := (hilox(sm64(x)) % (uint64(sh.nPerm) - i)) + i
			perm[i], perm[j] = perm[j], perm[i]
			weyl += 0x589965CC75374CC3
		}
	}
	copy(sh.perm16[:], perm[:16])

	v74 := uint64(0)
	v77 := uint64(0x33A213EC50FFE2E9)
	for i := 0; i < 16; i++ {
		v79 := sm64(k3 ^ v77 ^ 0x61CFE5E277BF0638)
		sh.mask16[i] = byte(v74 ^ v79 ^ (v79 >> 32))
		v74 += v47 + 17
		v77 += 0x589965CC75374CC3
	}

	v80 := v6H(&s, 7, 0, 0) % 0x89
	sh.f0 = uint16(v80 + 24)
	sh.f1 = uint16(min64(v80+v6H(&s, 8, 0, 0)%0x321+184, 730))
	sh.f2 = uint16(v6H(&s, 9, 0, 0)%7 + 2)
	sh.f3 = uint16(v6H(&s, 10, 0, 0)%0xA + 2)
	sh.f4 = uint16(v6H(&s, 11, 0, 0)%0x2A1 + 96)
	sh.f5 = uint16(v6H(&s, 29, 0, 0)%5 + 4)
	sh.f6 = uint16(v6H(&s, 28, 20556, 0)%0x29 + 8)
	sh.f7 = uint16(v6H(&s, 32, 0, 0)%0x59 + 8)

	sh.k86 = pm64(seedChain(&s) ^ 0xB08A85866E88D617)
	v68 := uint64(0x33A213EC50FFE2E9)
	for i := 0; i < 8; i++ {
		v88 := (sh.k86 >> 31) ^ v68 ^ sh.k86
		sh.tableA[i] = uint16(hilox(sm64(v88^0xA78EBA81D8BD0ABE))%0x44D + 360)
		sh.tableB[i] = uint16(hilox(sm64(v88^0x5B9444B58028643))%0x475 + 320)
		v68 += 0x589965CC75374CC3
	}

	sh.g0 = byte(v6H(&s, 28, 0, 0) % 3)
	sh.g1 = byte(v6H(&s, 16, 0, 0) % 3)
	sh.g2 = byte(v6H(&s, 17, 0, 0)%3 + 1)
	sh.g3 = byte(v6H(&s, 20, 0, 0)%0x39 + 8)
	sh.g4 = byte(v6H(&s, 18, 0, 0)%0xC + 2)
	sh.g5 = byte(v6H(&s, 19, 0, 0) & 0xF)
	return sh
}

func min64(a, b uint64) uint64 {
	if a < b {
		return a
	}
	return b
}

func (sh *v6Shape) prefixLen(rec uint32) int {
	k := pm64(seedChain(&sh.seed) ^ 0xFE083524FCA3AEE8)
	x := (0xE7037ED1A0B428DB*uint64(rec) - 0x70C6F8084D47F3CB) ^
		(k >> 31) ^ k ^ 0x5684A30538661C5C
	return int(sh.lo2) + int(fold32(pm64(x))%uint64(sh.range2))
}

func (sh *v6Shape) padLen(rec uint32, payload int, ivPending bool, v9 int) int {
	if payload == 0 {
		return 0
	}
	var v14 int64
	if rec < uint32(sh.f2) ||
		(sh.f3 != 0 && rec%uint32(sh.f3) == 0) ||
		int(sh.f4) >= payload {
		v14 = int64(sh.f0)
		if sh.f1 > sh.f0 {
			v14 += int64(v6H(&sh.seed, 0x22, uint32(payload), rec) % uint64(sh.f1-sh.f0+1))
		}
	}
	v16 := payload + v9 + 39
	if ivPending {
		v16 += int(sh.nPerm)
	}
	v17 := int64(v16) + v14
	var v18 int64
	if v17 <= 0x5B3 {
		v19 := v17 * int64(sh.f6)
		v48 := v19 / 0x64
		var v22 int64
		if rec > 7 || rec >= uint32(sh.f5) {
			v22 = int64(sh.tableB[v6H(&sh.seed, 0x23, uint32(v17), rec)&7])
		} else {
			v22 = int64(sh.tableA[rec])
		}
		if sh.g0 == 2 && sh.f7 != 0 {
			x := (0xE7037ED1A0B428DB*uint64(rec) - 0x70C6F8084D47F3CB) ^
				(sh.k86 >> 31) ^ sh.k86 ^ 0xC6F0DF9B686901D
			j := int64(hilox(sm64(x)) % (uint64(2*sh.f7) | 1))
			c := v22 - int64(sh.f7) + j
			if c <= 1 {
				v22 = 1
			} else {
				v22 = c
			}
		}
		var v28 int64
		if v6H(&sh.seed, 0x23, uint32(v48), rec)&1 != 0 {
			v28 = v22 - v19/0xC8
		} else {
			v28 = v22 + v48
		}
		if max64(v28, 0) >= v17 {
			v18 = v28
		} else {
			for i := 0; i < 300; i++ {
				v18 = int64(sh.tableB[v6H(&sh.seed, 0x25, uint32(v28), rec)&7])
				if v28 >= v18 {
					v18 = v28 + int64(sh.f1)
					if v18 > 0xFFFF {
						break
					}
				}
				if v18 >= v17 {
					break
				}
				v28 = v18
			}
		}
		if v18 <= 1 {
			v18 = 1
		}
	} else {
		v18 = v17
	}
	v31 := v18 - v17
	if v31 >= 0x2DA {
		v31 = 730
	}
	var v32 int64
	if v18 > v17 {
		v32 = v31
	}
	return int(v32 + v14)
}

func max64(a, b int64) int64 {
	if a > b {
		return a
	}
	return b
}

// v6Mix swaps bytes between the pad block and the sealed payload — the
// self-inverse operation `sub_10015A02C` applies on both directions.
func (sh *v6Shape) v6Mix(rec uint32, pad, sealed []byte) {
	v6 := len(pad)
	if len(sealed) < v6 {
		v6 = len(sealed)
	}
	if v6 == 0 {
		return
	}
	if sh.g1 == 1 {
		blk := int(sh.g3)
		for v8 := 0; v8 < int(sh.g2); v8++ {
			if blk+blk*(v8&1) <= v6 {
				for off := blk * (v8 & 1); off+blk <= v6; off += 2 * blk {
					for j := 0; j < blk; j++ {
						pad[off+j], sealed[off+j] = sealed[off+j], pad[off+j]
					}
				}
			}
		}
		return
	}
	for v16 := uint64(0); v16 < uint64(sh.g2); v16++ {
		v18 := uint64(sh.g5)
		if sh.g1 == 2 {
			x := (0xE7037ED1A0B428DB*uint64(rec) - 0x70C6F8084D47F3CB) ^
				sh.k16 ^ 0xDAA66D2C7DDF743F ^
				(0x589965CC75374CC3*v16 + 0x33A213EC50FFE2E9)
			v18 += fold32(sm64(x))
		}
		step := int(uint64(sh.g4) + v16%3)
		for off := int(v18 % uint64(step)); off < v6; off += step {
			pad[off], sealed[off] = sealed[off], pad[off]
		}
	}
}

// snell6ReadIV consumes the n_perm-byte IV blob and recovers the IV via the
// seeded permutation and mask — the same bytes the peer scattered.
func snell6ReadIV(r io.Reader, sh *v6Shape) ([]byte, error) {
	blob := make([]byte, sh.nPerm)
	if _, err := io.ReadFull(r, blob); err != nil {
		return nil, err
	}
	iv := make([]byte, 16)
	for i := 0; i < 16; i++ {
		iv[i] = sh.mask16[i] ^ blob[sh.perm16[i]]
	}
	return iv, nil
}

// snell6WriteIV emits the server's own IV blob: n_perm random bytes with the
// 16 masked IV bytes at the permuted positions.
func snell6WriteIV(w io.Writer, sh *v6Shape, iv []byte) error {
	blob := make([]byte, sh.nPerm)
	if _, err := rand.Read(blob); err != nil {
		return err
	}
	for i := 0; i < 16; i++ {
		blob[sh.perm16[i]] = sh.mask16[i] ^ iv[i]
	}
	_, err := w.Write(blob)
	return err
}

// snell6WriteRecord emits one shaped record: [prefix][sealed hdr][pad][sealed
// payload], pad↔payload mixed when pad > 0.
func snell6WriteRecord(w io.Writer, sh *v6Shape, g cipher.AEAD, nonce []byte, rec *uint32, ivSent bool, data []byte) error {
	v9 := sh.prefixLen(*rec)
	v10 := sh.padLen(*rec, len(data), !ivSent, v9)
	prefix := make([]byte, v9)
	if _, err := rand.Read(prefix); err != nil {
		return err
	}
	hdr := []byte{0x04, 0, 0, byte(v10 >> 8), byte(v10), byte(len(data) >> 8), byte(len(data))}
	if _, err := w.Write(prefix); err != nil {
		return err
	}
	if _, err := w.Write(g.Seal(nil, nonce, hdr, prefix)); err != nil {
		return err
	}
	incNonce(nonce)
	if len(data) == 0 {
		*rec++
		return nil
	}
	pad := make([]byte, v10)
	if _, err := rand.Read(pad); err != nil {
		return err
	}
	ct := g.Seal(nil, nonce, data, pad)
	incNonce(nonce)
	if v10 > 0 {
		sh.v6Mix(*rec, pad, ct)
	}
	if _, err := w.Write(pad); err != nil {
		return err
	}
	if _, err := w.Write(ct); err != nil {
		return err
	}
	*rec++
	return nil
}

// snell6ReadRecord parses one shaped record from the stream, tracking the
// record index the shaping needs. Returns (data, fin, err).
func snell6ReadRecord(r io.Reader, sh *v6Shape, g cipher.AEAD, nonce []byte, rec *uint32) ([]byte, bool, error) {
	v9 := sh.prefixLen(*rec)
	prefix := make([]byte, v9+23)
	if _, err := io.ReadFull(r, prefix); err != nil {
		return nil, false, err
	}
	plain, err := g.Open(prefix[v9:v9][:0], nonce, prefix[v9:], prefix[:v9])
	if err != nil {
		return nil, false, fmt.Errorf("snell6 header: %w", err)
	}
	incNonce(nonce)
	if len(plain) != 7 || plain[0] != 4 {
		return nil, false, fmt.Errorf("snell6 header magic %x", plain[0])
	}
	pad := int(binary.BigEndian.Uint16(plain[3:5]))
	n := int(binary.BigEndian.Uint16(plain[5:7]))
	*rec++
	if n == 0 {
		if pad != 0 {
			return nil, false, fmt.Errorf("snell6 empty record with padding")
		}
		return nil, true, nil
	}
	body := make([]byte, pad+n+tagLen)
	if _, err := io.ReadFull(r, body); err != nil {
		return nil, false, err
	}
	padb := body[:pad]
	sealed := body[pad:]
	if pad > 0 {
		sh.v6Mix(*rec-1, padb, sealed)
	}
	data, err := g.Open(sealed[:0], nonce, sealed, padb)
	if err != nil && pad > 0 {
		// The retry path: re-mix restores wire order, then open as-is.
		sh.v6Mix(*rec-1, padb, sealed)
		data, err = g.Open(sealed[:0], nonce, sealed, padb)
	}
	if err != nil {
		return nil, false, fmt.Errorf("snell6 payload: %w", err)
	}
	incNonce(nonce)
	return data, false, nil
}

func snell6shapedUDP(conn net.Conn, sh *v6Shape, in, out cipher.AEAD, rN, wN []byte, rRec, wRec *uint32) error {
	if err := snell6WriteRecord(conn, sh, out, wN, wRec, true, []byte{0}); err != nil {
		return err
	}
	upstreams := map[string]*net.UDPConn{}
	stop := make(chan struct{})
	defer func() {
		close(stop)
		for _, up := range upstreams {
			up.Close()
		}
	}()
	var wmu sync.Mutex
	writeRec := func(data []byte) error {
		wmu.Lock()
		defer wmu.Unlock()
		return snell6WriteRecord(conn, sh, out, wN, wRec, true, data)
	}
	spawn := func(up *net.UDPConn) {
		go func() {
			buf := make([]byte, 0x3FFF)
			for {
				up.SetReadDeadline(time.Now().Add(100 * time.Millisecond))
				n, addr, err := up.ReadFromUDP(buf)
				if n > 0 && err == nil {
					if hdr, herr := snellUDPReplyAddr(addr.IP, uint16(addr.Port)); herr == nil {
						_ = writeRec(append(hdr, buf[:n]...))
					}
				}
				if err != nil {
					if ne, ok := err.(net.Error); !ok || !ne.Timeout() {
						return
					}
				}
				select {
				case <-stop:
					return
				default:
				}
			}
		}()
	}
	for {
		rec, fin, err := snell6ReadRecord(conn, sh, in, rN, rRec)
		if err != nil {
			return err
		}
		if fin {
			return nil
		}
		if len(rec) < 1 || rec[0] != 0x01 {
			return fmt.Errorf("snell6 udp frame tag %x", rec[0])
		}
		host, port, off, err := snellAddr(rec[1:])
		if err != nil {
			return err
		}
		key := net.JoinHostPort(host, strconv.Itoa(int(port)))
		up := upstreams[key]
		if up == nil {
			ua, err := net.ResolveUDPAddr("udp", key)
			if err != nil {
				return err
			}
			up, err = net.DialUDP("udp", nil, ua)
			if err != nil {
				return err
			}
			upstreams[key] = up
			spawn(up)
		}
		if _, err := up.Write(rec[1+off:]); err != nil {
			return err
		}
	}
}

func snell6shapedHandle(conn net.Conn, psk string) error {
	defer conn.Close()
	sh := v6Derive(psk)
	iv, err := snell6ReadIV(conn, sh)
	if err != nil {
		return err
	}
	in, err := snell45New(psk, iv)
	if err != nil {
		return err
	}
	outIV := make([]byte, 16)
	if _, err := rand.Read(outIV); err != nil {
		return err
	}
	out, err := snell45New(psk, outIV)
	if err != nil {
		return err
	}
	if err := snell6WriteIV(conn, sh, outIV); err != nil {
		return err
	}
	rN, wN := make([]byte, 12), make([]byte, 12)
	rRec, wRec := uint32(0), uint32(0)
	head, fin, err := snell6ReadRecord(conn, sh, in, rN, &rRec)
	if err != nil {
		return err
	}
	if fin || len(head) < 3 || head[0] != 0x01 || head[2] != 0x00 {
		return fmt.Errorf("snell6: bad handshake %x", head)
	}
	if head[1] == 6 {
		return snell6shapedUDP(conn, sh, in, out, rN, wN, &rRec, &wRec)
	}
	if head[1] != 1 && head[1] != 5 {
		return fmt.Errorf("snell6: unsupported cmd %d", head[1])
	}
	if len(head) < 4 {
		return fmt.Errorf("snell6: short connect head")
	}
	hlen := int(head[3])
	if len(head) < 4+hlen+2 {
		return fmt.Errorf("snell6: short connect addr")
	}
	host := string(head[4 : 4+hlen])
	port := binary.BigEndian.Uint16(head[4+hlen : 4+hlen+2])
	up, err := net.Dial("tcp", net.JoinHostPort(host, strconv.Itoa(int(port))))
	if err != nil {
		msg := append([]byte{1, byte(len(err.Error()))}, err.Error()...)
		return snell6WriteRecord(conn, sh, out, wN, &wRec, true, msg)
	}
	defer up.Close()
	fmt.Printf("snell6shaped connect %s:%d\n", host, port)
	if err := snell6WriteRecord(conn, sh, out, wN, &wRec, true, []byte{0}); err != nil {
		return err
	}
	done := make(chan struct{})
	go func() {
		defer close(done)
		buf := make([]byte, 0x3FFF)
		for {
			n, err := up.Read(buf)
			if n > 0 {
				if werr := snell6WriteRecord(conn, sh, out, wN, &wRec, true, buf[:n]); werr != nil {
					return
				}
			}
			if err != nil {
				_ = snell6WriteRecord(conn, sh, out, wN, &wRec, true, nil)
				return
			}
		}
	}()
	for {
		rec, fin, err := snell6ReadRecord(conn, sh, in, rN, &rRec)
		if err != nil {
			return err
		}
		if fin {
			if tc, ok := up.(*net.TCPConn); ok {
				tc.CloseWrite()
			}
			<-done
			return nil
		}
		if _, err := up.Write(rec); err != nil {
			return err
		}
	}
}

func serveSnell(port string, psk string, ver int, mode string, reuse bool, tlsCertPath string, obfs string) error {
	if obfs == "quic" {
		return serveSnellQuic(port, psk, ver, mode, reuse, tlsCertPath)
	}
	ln, err := net.Listen("tcp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	kind := fmt.Sprintf("snell v%d (%s)", ver, mode)
	if obfs != "" {
		kind += " obfs=" + obfs
	}
	if tlsCertPath != "" {
		host := "snell-session.test"
		cert, der, err := selfSignedCert(host)
		if err != nil {
			return err
		}
		if err := os.WriteFile(tlsCertPath, der, 0o600); err != nil {
			return err
		}
		ln = tls.NewListener(ln, &tls.Config{Certificates: []tls.Certificate{cert}})
		kind += " over TLS (cert " + host + ")"
	}
	fmt.Printf("listening %s %s\n", ln.Addr(), kind)
	for {
		conn, err := ln.Accept()
		if err != nil {
			return err
		}
		// The obfs layer unwraps its disguise into the stream the handler
		// expects, exactly like the SS legs: the GET-body request is
		// consumed and a 200-OK prologue rides ahead of the first reply,
		// while the tls disguise yields the ticket payload then de-frames.
		switch obfs {
		case "":
		case "http":
			br, herr := httpObfsServe(conn)
			if herr != nil {
				conn.Close()
				continue
			}
			conn = &prefixConn{
				Conn:   &bufConn{conn, br},
				prefix: []byte("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\n\r\n"),
			}
		case "tls":
			c, herr := tlsObfsServe(conn)
			if herr != nil {
				conn.Close()
				continue
			}
			conn = c
		default:
			conn.Close()
			fmt.Printf("snell obfs %q is not implemented by the peer\n", obfs)
			continue
		}
		// Session routing mirrors PacketTunnel's `supportsMux`: v2 is always a
		// record-framed session conn; v4-6 are session conns when reuse is
		// on. The plaintext cmd-5 form only exists on the QUIC leg.
		switch {
		case ver == 2:
			go snell2MuxHandle(conn, evpBytesToKey(psk, keyLen), port)
		case reuse && ver == 6:
			go snell6MuxHandle(conn, psk, mode, port)
		case reuse && ver >= 4:
			go snell45MuxHandle(conn, psk, port)
		case ver == 6 && (mode == "raw" || mode == "unsafe-raw" || mode == "unsafe_raw"):
			go snell6rawHandle(conn)
		case ver == 6 && (mode == "shaped" || mode == "0" || mode == ""):
			go snell6shapedHandle(conn, psk)
		case ver >= 4:
			go snell45Handle(conn, psk)
		default:
			go snell3Handle(conn, evpBytesToKey(psk, keyLen))
		}
	}
}

// --- vmess over single-QUIC (DLWQuicSocket for the Vmess class) -----------
//
// The client runs `isSingleQuic`: one QUIC conn, one bidi stream, and the
// vmess AEAD head + `none`-security `[len:2][plain]` body frames on it —
// `sub_1001D1FBC` forces security=0 when the settings carry transport=2, and
// `sub_1001D19E0`'s `!settings[115]` gate keeps the SHAKE length masker off.

func vmessSha256(d []byte) []byte { s := sha256.Sum256(d); return s[:] }

// vmessMac is the `Hashing::Mac` level: HMAC keyed by k whose inner hash is
// the previous level — the recursive chain `kdf` builds.
func vmessMac(k []byte, inner func([]byte) []byte) func([]byte) []byte {
	return func(data []byte) []byte {
		var kk [64]byte
		if len(k) > 64 {
			copy(kk[:32], inner(k))
		} else {
			copy(kk[:], k)
		}
		var ipad, opad [64]byte
		for i := 0; i < 64; i++ {
			ipad[i] = 0x36 ^ kk[i]
			opad[i] = 0x5c ^ kk[i]
		}
		ih := inner(append(ipad[:], data...))
		return inner(append(opad[:], ih...))
	}
}

func vmessKdf(key []byte, path ...[]byte) []byte {
	inner := vmessMac([]byte("VMess AEAD KDF"), vmessSha256)
	for _, p := range path {
		inner = vmessMac(p, inner)
	}
	return inner(key)
}

func vmessKdf16(key []byte, path ...[]byte) []byte { return vmessKdf(key, path...)[:16] }

func vmessGcm(key []byte) (cipher.AEAD, error) {
	b, err := aes.NewCipher(key)
	if err != nil {
		return nil, err
	}
	return cipher.NewGCM(b)
}

func fnv1a(data []byte) uint32 {
	h := uint32(0x811c9dc5)
	for _, b := range data {
		h ^= uint32(b)
		h *= 0x01000193
	}
	return h
}

// serveVmessQuic listens for `obfs=quic` vmess conns. `tlsCertPath` gets the
// self-signed DER so the client can pin it.
func serveVmessQuic(port string, uuidStr string, tlsCertPath string) error {
	uuidBytes, err := parseUUID(uuidStr)
	if err != nil {
		return err
	}
	cert, der, err := selfSignedCert("vmess-quic.test")
	if err != nil {
		return err
	}
	if tlsCertPath != "" {
		if err := os.WriteFile(tlsCertPath, der, 0o600); err != nil {
			return err
		}
	}
	udp, err := net.ListenUDP("udp", &net.UDPAddr{IP: net.ParseIP("127.0.0.1"), Port: mustPort(port)})
	if err != nil {
		return err
	}
	qln, err := quic.ListenEarly(udp, &tls.Config{
		Certificates: []tls.Certificate{cert},
		NextProtos:   []string{"hq-29", "h2"},
	}, &quic.Config{})
	if err != nil {
		return err
	}
	fmt.Printf("listening %s vmess obfs=quic (cert vmess-quic.test)\n", udp.LocalAddr())
	ctx := context.Background()
	for {
		conn, err := qln.Accept(ctx)
		if err != nil {
			return err
		}
		go func() {
			str, err := conn.AcceptStream(ctx)
			if err != nil {
				conn.CloseWithError(0, "")
				return
			}
			vmessQuicHandle(&quicStreamConn{Stream: str, conn: conn}, uuidBytes)
		}()
	}
}

func vmessQuicHandle(c io.ReadWriteCloser, uuid [16]byte) error {
	defer c.Close()
	ck := md5.Sum(append(append([]byte{}, uuid[:]...), []byte("c48619fe-8f02-49e0-b9e9-edf763e17e21")...))
	cmdKey := ck[:]

	// auth id — one AES-128-ECB block; the plaintext ends in a CRC32 over the
	// timestamp+random prefix, which is how a wrong uuid is told apart.
	auth := make([]byte, 16)
	if _, err := io.ReadFull(c, auth); err != nil {
		return err
	}
	ak, _ := aes.NewCipher(vmessKdf16(cmdKey, []byte("AES Auth ID Encryption")))
	plain := make([]byte, 16)
	ak.Decrypt(plain, auth)
	if crc32.ChecksumIEEE(plain[:12]) != binary.BigEndian.Uint32(plain[12:16]) {
		return fmt.Errorf("vmess-quic: auth id CRC mismatch (unknown user)")
	}

	// sealed length, then the nonce, then the sealed head.
	sl := make([]byte, 18)
	if _, err := io.ReadFull(c, sl); err != nil {
		return err
	}
	nonce := make([]byte, 8)
	if _, err := io.ReadFull(c, nonce); err != nil {
		return err
	}
	lg, err := vmessGcm(vmessKdf16(cmdKey, []byte("VMess Header AEAD Key_Length"), auth, nonce))
	if err != nil {
		return err
	}
	lb, err := lg.Open(nil, vmessKdf(cmdKey, []byte("VMess Header AEAD Nonce_Length"), auth, nonce)[:12], sl, auth)
	if err != nil {
		return fmt.Errorf("vmess-quic: length seal: %w", err)
	}
	headLen := int(binary.BigEndian.Uint16(lb))
	sh := make([]byte, headLen+16)
	if _, err := io.ReadFull(c, sh); err != nil {
		return err
	}
	hg, err := vmessGcm(vmessKdf16(cmdKey, []byte("VMess Header AEAD Key"), auth, nonce))
	if err != nil {
		return err
	}
	head, err := hg.Open(nil, vmessKdf(cmdKey, []byte("VMess Header AEAD Nonce"), auth, nonce)[:12], sh, auth)
	if err != nil {
		return fmt.Errorf("vmess-quic: head seal: %w", err)
	}
	if len(head) < 41 || fnv1a(head[:len(head)-4]) != binary.BigEndian.Uint32(head[len(head)-4:]) {
		return fmt.Errorf("vmess-quic: head checksum failed")
	}
	bodyIV := head[1:17]
	bodyKey := head[17:33]
	respAuth := head[33]
	padLen := int(head[35]) >> 4
	cmd := head[37]
	pos := 38
	port := binary.BigEndian.Uint16(head[pos : pos+2])
	pos += 2
	var host string
	switch head[pos] {
	case 1:
		pos++
		host = net.IP(head[pos : pos+4]).String()
		pos += 4
	case 2:
		pos++
		dl := int(head[pos])
		pos++
		host = string(head[pos : pos+dl])
		pos += dl
	case 3:
		pos++
		host = net.IP(head[pos : pos+16]).String()
		pos += 16
	default:
		return fmt.Errorf("vmess-quic: bad atyp %x", head[pos])
	}
	pos += padLen
	fmt.Printf("vmess-quic connect %s:%d cmd=%d\n", host, port, cmd)

	// Response: len record + 4-byte head, keyed on sha256(body_key/iv).
	respKey := sha256.Sum256(bodyKey)
	respIv := sha256.Sum256(bodyIV)
	rk := respKey[:16]
	ri := respIv[:16]
	lg2, _ := vmessGcm(vmessKdf16(rk, []byte("AEAD Resp Header Len Key")))
	lr := lg2.Seal(nil, vmessKdf(ri, []byte("AEAD Resp Header Len IV"))[:12], []byte{0, 4}, nil)
	hg2, _ := vmessGcm(vmessKdf16(rk, []byte("AEAD Resp Header Key")))
	hr := hg2.Seal(nil, vmessKdf(ri, []byte("AEAD Resp Header IV"))[:12], []byte{respAuth, 0, 0, 0}, nil)
	if _, err := c.Write(append(lr, hr...)); err != nil {
		return err
	}

	up, err := net.DialTimeout("tcp", net.JoinHostPort(host, strconv.Itoa(int(port))), 10*time.Second)
	if err != nil {
		return fmt.Errorf("vmess-quic: dial %s:%d: %w", host, port, err)
	}
	defer up.Close()

	// `none` security on a QUIC transport: unmasked `[len:2BE][payload]`
	// frames both ways — `settings[115]=2` keeps the shake masker off.
	done := make(chan struct{})
	go func() {
		defer close(done)
		buf := make([]byte, 16*1024)
		for {
			n, err := up.Read(buf)
			if n > 0 {
				off := 0
				for off < n {
					m := n - off
					if m > 0xFFFE {
						m = 0xFFFE
					}
					fr := make([]byte, 2+m)
					binary.BigEndian.PutUint16(fr, uint16(m))
					copy(fr[2:], buf[off:off+m])
					if _, werr := c.Write(fr); werr != nil {
						return
					}
					off += m
				}
			}
			if err != nil {
				return
			}
		}
	}()
	for {
		lb2 := make([]byte, 2)
		if _, err := io.ReadFull(c, lb2); err != nil {
			if tc, ok := up.(*net.TCPConn); ok {
				tc.CloseWrite()
			}
			<-done
			return nil
		}
		pl := make([]byte, binary.BigEndian.Uint16(lb2))
		if _, err := io.ReadFull(c, pl); err != nil {
			return err
		}
		if _, err := up.Write(pl); err != nil {
			return err
		}
	}
}

// --- vless over single-QUIC (same DLWQuicSocket path, VLESS class) --------
//
// The head is plaintext `[0][uuid:16][addonLen][addon][cmd][port:2BE][atyp]
// [addr]` on the QUIC stream — `isSingleQuic` swaps the transport under the
// same `DLWVmessBackend`, no crypto beyond QUIC's own TLS.

func serveVlessQuic(port string, uuidStr string, tlsCertPath string) error {
	uuidBytes, err := parseUUID(uuidStr)
	if err != nil {
		return err
	}
	cert, der, err := selfSignedCert("vless-quic.test")
	if err != nil {
		return err
	}
	if tlsCertPath != "" {
		if err := os.WriteFile(tlsCertPath, der, 0o600); err != nil {
			return err
		}
	}
	udp, err := net.ListenUDP("udp", &net.UDPAddr{IP: net.ParseIP("127.0.0.1"), Port: mustPort(port)})
	if err != nil {
		return err
	}
	qln, err := quic.ListenEarly(udp, &tls.Config{
		Certificates: []tls.Certificate{cert},
		NextProtos:   []string{"hq-29", "h2"},
	}, &quic.Config{})
	if err != nil {
		return err
	}
	fmt.Printf("listening %s vless obfs=quic (cert vless-quic.test)\n", udp.LocalAddr())
	ctx := context.Background()
	for {
		conn, err := qln.Accept(ctx)
		if err != nil {
			return err
		}
		go func() {
			str, err := conn.AcceptStream(ctx)
			if err != nil {
				conn.CloseWithError(0, "")
				return
			}
			vlessQuicHandle(&quicStreamConn{Stream: str, conn: conn}, uuidBytes)
		}()
	}
}

func vlessQuicHandle(c io.ReadWriteCloser, uuid [16]byte) error {
	defer c.Close()
	head := make([]byte, 19)
	if _, err := io.ReadFull(c, head); err != nil {
		return err
	}
	if head[0] != 0 || !bytes.Equal(head[1:17], uuid[:]) {
		return fmt.Errorf("vless-quic: bad version/uuid")
	}
	pos := 17
	addonLen := int(head[pos])
	pos++
	if addonLen > 0 {
		if _, err := io.ReadFull(c, make([]byte, addonLen)); err != nil {
			return err
		}
	}
	cmd := head[pos]
	pos++
	pb := make([]byte, 2)
	if _, err := io.ReadFull(c, pb); err != nil {
		return err
	}
	port := binary.BigEndian.Uint16(pb)
	ab := make([]byte, 1)
	if _, err := io.ReadFull(c, ab); err != nil {
		return err
	}
	var host string
	switch ab[0] {
	case 1:
		a := make([]byte, 4)
		io.ReadFull(c, a)
		host = net.IP(a).String()
	case 2:
		dl := make([]byte, 1)
		io.ReadFull(c, dl)
		d := make([]byte, dl[0])
		io.ReadFull(c, d)
		host = string(d)
	case 3:
		a := make([]byte, 16)
		io.ReadFull(c, a)
		host = net.IP(a).String()
	default:
		return fmt.Errorf("vless-quic: bad atyp %x", ab[0])
	}
	fmt.Printf("vless-quic connect %s:%d cmd=%d\n", host, port, cmd)

	up, err := net.DialTimeout("tcp", net.JoinHostPort(host, strconv.Itoa(int(port))), 10*time.Second)
	if err != nil {
		return fmt.Errorf("vless-quic: dial %s:%d: %w", host, port, err)
	}
	defer up.Close()
	// Response head `[ver][addonLen]` then the raw stream, both ways.
	if _, err := c.Write([]byte{0, 0}); err != nil {
		return err
	}
	done := make(chan struct{})
	go func() {
		io.Copy(c, up)
		close(done)
	}()
	io.Copy(up, c)
	<-done
	return nil
}

func parseUUID(s string) ([16]byte, error) {
	var out [16]byte
	hexStr := strings.ReplaceAll(s, "-", "")
	if len(hexStr) != 32 {
		return out, fmt.Errorf("uuid %q needs 32 hex digits", s)
	}
	b, err := hex.DecodeString(hexStr)
	if err != nil {
		return out, err
	}
	copy(out[:], b)
	return out, nil
}

// quicStreamConn adapts a quic-go stream to net.Conn so the snell handlers
// run unchanged over QUIC — `DLWQuicSocket`'s server-side mirror: one bidi
// stream carries the record layer's bytes unchanged.
type quicStreamConn struct {
	*quic.Stream
	conn *quic.Conn
}

func (q *quicStreamConn) LocalAddr() net.Addr  { return q.conn.LocalAddr() }
func (q *quicStreamConn) RemoteAddr() net.Addr { return q.conn.RemoteAddr() }

// serveSnellQuic is the `obfs=quic` leg: the whole snell session — record
// layer, handshake, relay — rides inside one bidirectional QUIC stream,
// exactly the contract `isSingleQuic` -> `DLWQuicSocket` gives the client.
func serveSnellQuic(port string, psk string, ver int, mode string, reuse bool, tlsCertPath string) error {
	cert, der, err := selfSignedCert("snell-quic.test")
	if err != nil {
		return err
	}
	if tlsCertPath != "" {
		if err := os.WriteFile(tlsCertPath, der, 0o600); err != nil {
			return err
		}
	}
	udp, err := net.ListenUDP("udp", &net.UDPAddr{IP: net.ParseIP("127.0.0.1"), Port: mustPort(port)})
	if err != nil {
		return err
	}
	qln, err := quic.ListenEarly(udp, &tls.Config{
		Certificates: []tls.Certificate{cert},
		NextProtos:   []string{"hq-29", "h2"},
	}, &quic.Config{})
	if err != nil {
		return err
	}
	fmt.Printf("listening %s snell v%d obfs=quic (cert snell-quic.test)\n", udp.LocalAddr(), ver)
	ctx := context.Background()
	for {
		conn, err := qln.Accept(ctx)
		if err != nil {
			return err
		}
		go func() {
			str, err := conn.AcceptStream(ctx)
			if err != nil {
				conn.CloseWithError(0, "")
				return
			}
			c := &quicStreamConn{Stream: str, conn: conn}
			switch {
			case ver == 2 || (reuse && ver >= 4):
				snellSessionHandle(c)
			case ver == 6 && (mode == "raw" || mode == "unsafe-raw" || mode == "unsafe_raw"):
				snell6rawHandle(c)
			case ver == 6 && (mode == "shaped" || mode == "0" || mode == ""):
				snell6shapedHandle(c, psk)
			case ver >= 4:
				snell45Handle(c, psk)
			default:
				snell3Handle(c, evpBytesToKey(psk, keyLen))
			}
		}()
	}
}

// snellSessionHandle is the cmd-5 form: a plaintext `[01][05][00][hlen][host]`
// + `[port:2]` handshake inside the (optionally TLS) session transport, a
// one-byte status, then a raw relay. No record layer — TLS is the crypto.
func snellSessionHandle(conn net.Conn) error {
	defer conn.Close()
	head := make([]byte, 4)
	if _, err := io.ReadFull(conn, head); err != nil {
		return err
	}
	if head[0] != 0x01 || head[2] != 0x00 {
		return fmt.Errorf("snell session: bad handshake head %x", head)
	}
	if head[1] != 0x05 {
		return fmt.Errorf("snell session: cmd %x, want 5", head[1])
	}
	hlen := int(head[3])
	host := make([]byte, hlen+2)
	if _, err := io.ReadFull(conn, host); err != nil {
		return err
	}
	target := net.JoinHostPort(string(host[:hlen]), strconv.Itoa(int(host[hlen])<<8|int(host[hlen+1])))
	up, err := net.DialTimeout("tcp", target, 10*time.Second)
	if err != nil {
		conn.Write([]byte{2})
		return fmt.Errorf("snell session: dial %s: %w", target, err)
	}
	defer up.Close()
	if _, err := conn.Write([]byte{0}); err != nil {
		return err
	}
	go func() {
		io.Copy(up, conn)
		if tc, ok := up.(*net.TCPConn); ok {
			tc.CloseWrite()
		}
	}()
	io.Copy(conn, up)
	return nil
}

// snellRecIO abstracts the per-version record layer for a session conn —
// one record in, one record out, plus the empty-record FIN.
type snellRecIO struct {
	read  func() (rec []byte, fin bool, err error)
	write func(data []byte) error
	fin   func() error
}

// snellMuxServe is the server side of `DLWSnellSession`: record #1 is a
// CONNECT to the server itself — the session anchor (cmd 1 for v4-6, cmd 5
// for v2) — which carries no status byte. Every later record opens a
// member: a cmd-5 head, a one-record status, payload records, and an
// empty-record FIN, strictly one member at a time.
func snellMuxServe(rw snellRecIO, selfPort string) error {
	rec, fin, err := rw.read()
	if err != nil {
		return err
	}
	if fin || len(rec) < 6 || rec[0] != 0x01 || rec[2] != 0x00 {
		return fmt.Errorf("snell-mux: bad anchor %x", rec)
	}
	if rec[1] != 1 && rec[1] != 5 {
		return fmt.Errorf("snell-mux: anchor cmd %d", rec[1])
	}
	hlen := int(rec[3])
	if len(rec) < 4+hlen+2 {
		return fmt.Errorf("snell-mux: short anchor")
	}
	host := string(rec[4 : 4+hlen])
	port := binary.BigEndian.Uint16(rec[4+hlen : 4+hlen+2])
	if strconv.Itoa(int(port)) != selfPort {
		return fmt.Errorf("snell-mux: anchor %s:%d is not the server", host, port)
	}
	fmt.Printf("snell-mux session anchored on %s:%d\n", host, port)
	for {
		rec, fin, err := rw.read()
		if err != nil {
			return err
		}
		if fin {
			continue
		}
		if len(rec) < 6 || rec[0] != 0x01 || rec[2] != 0x00 || rec[1] != 5 {
			return fmt.Errorf("snell-mux: member head %x", rec)
		}
		hlen := int(rec[3])
		if len(rec) < 4+hlen+2 {
			return fmt.Errorf("snell-mux: short member head")
		}
		host := string(rec[4 : 4+hlen])
		port := binary.BigEndian.Uint16(rec[4+hlen : 4+hlen+2])
		up, err := net.Dial("tcp", net.JoinHostPort(host, strconv.Itoa(int(port))))
		if err != nil {
			// The refusal form: [code][reserved][reason].
			msg := append([]byte{1, 0}, err.Error()...)
			if werr := rw.write(msg); werr != nil {
				return werr
			}
			continue
		}
		fmt.Printf("snell-mux connect %s:%d\n", host, port)
		if err := rw.write([]byte{0}); err != nil {
			up.Close()
			return err
		}
		err = snellMuxRelay(rw, up)
		up.Close()
		if err != nil {
			return err
		}
	}
}

// snellMuxRelay runs one member: upstream->client in a pump goroutine,
// client->upstream on the caller until the empty-record FIN, then the
// pump drains and the server answers with its own FIN record.
func snellMuxRelay(rw snellRecIO, up net.Conn) error {
	var wmu sync.Mutex
	done := make(chan struct{})
	go func() {
		defer close(done)
		buf := make([]byte, 0x3FFF)
		for {
			n, err := up.Read(buf)
			if n > 0 {
				wmu.Lock()
				werr := rw.write(buf[:n])
				wmu.Unlock()
				if werr != nil {
					return
				}
			}
			if err != nil {
				return
			}
		}
	}()
	for {
		rec, fin, err := rw.read()
		if err != nil {
			up.Close()
			<-done
			return err
		}
		if fin {
			if tc, ok := up.(*net.TCPConn); ok {
				tc.CloseWrite()
			}
			break
		}
		if _, err := up.Write(rec); err != nil {
			up.Close()
			<-done
			return err
		}
	}
	// The upstream tail still belongs to this member; bound the drain so a
	// peer that never half-closes cannot park the session.
	select {
	case <-done:
	case <-time.After(5 * time.Second):
		up.Close()
		<-done
	}
	wmu.Lock()
	defer wmu.Unlock()
	return rw.fin()
}

// snell45MuxHandle is the v4/v5 (and v6 unshaped) session conn: the sealed
// record layer around snellMuxServe.
func snell45MuxHandle(conn net.Conn, psk string, selfPort string) error {
	defer conn.Close()
	iv := make([]byte, 16)
	if _, err := io.ReadFull(conn, iv); err != nil {
		return err
	}
	in, err := snell45New(psk, iv)
	if err != nil {
		return err
	}
	rN := make([]byte, 12)
	outIV := make([]byte, 16)
	if _, err := rand.Read(outIV); err != nil {
		return err
	}
	out, err := snell45New(psk, outIV)
	if err != nil {
		return err
	}
	wN := make([]byte, 12)
	if _, err := conn.Write(outIV); err != nil {
		return err
	}
	return snellMuxServe(snellRecIO{
		read:  func() ([]byte, bool, error) { return snell45ReadRecord(conn, in, rN) },
		write: func(d []byte) error { return snell45WriteRecord(conn, out, wN, 0, d) },
		fin:   func() error { return snell45WriteRecord(conn, out, wN, 0, nil) },
	}, selfPort)
}

// snell2MuxHandle is the v2 session conn: a Shadowsocks record stream whose
// empty chunk is the member FIN.
func snell2MuxHandle(conn net.Conn, master []byte, selfPort string) error {
	defer conn.Close()
	salt := make([]byte, keyLen)
	if _, err := io.ReadFull(conn, salt); err != nil {
		return err
	}
	rAEAD, err := newAEAD(hkdfSHA1(master, salt, "ss-subkey", keyLen))
	if err != nil {
		return err
	}
	rNonce := make([]byte, rAEAD.NonceSize())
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
	return snellMuxServe(snellRecIO{
		read: func() ([]byte, bool, error) {
			rec, err := readRecord(conn, rAEAD, rNonce)
			if err == io.EOF {
				return nil, true, nil
			}
			return rec, false, err
		},
		write: func(d []byte) error { return writeRecord(conn, wAEAD, wNonce, d) },
		fin:   func() error { return writeRecord(conn, wAEAD, wNonce, nil) },
	}, selfPort)
}

// snell6MuxHandle is the v6 shaped session conn — the V60 record layer
// around snellMuxServe. `mode` selects the codec exactly like the one-shot
// handlers do: shaped is the V60 layer, unsafe-raw is plaintext records,
// and anything else is the unpadded V45 layer.
func snell6MuxHandle(conn net.Conn, psk string, mode string, selfPort string) error {
	defer conn.Close()
	if mode == "raw" || mode == "unsafe-raw" || mode == "unsafe_raw" {
		return snellMuxServe(snellRecIO{
			read:  func() ([]byte, bool, error) { return snell6rawRead(conn) },
			write: func(d []byte) error { return snell6rawWrite(conn, d) },
			fin:   func() error { return snell6rawWrite(conn, nil) },
		}, selfPort)
	}
	if mode != "shaped" && mode != "0" && mode != "" {
		return snell45MuxHandle(conn, psk, selfPort)
	}
	sh := v6Derive(psk)
	iv, err := snell6ReadIV(conn, sh)
	if err != nil {
		return err
	}
	in, err := snell45New(psk, iv)
	if err != nil {
		return err
	}
	outIV := make([]byte, 16)
	if _, err := rand.Read(outIV); err != nil {
		return err
	}
	out, err := snell45New(psk, outIV)
	if err != nil {
		return err
	}
	if err := snell6WriteIV(conn, sh, outIV); err != nil {
		return err
	}
	rN, wN := make([]byte, 12), make([]byte, 12)
	rRec, wRec := uint32(0), uint32(0)
	return snellMuxServe(snellRecIO{
		read:  func() ([]byte, bool, error) { return snell6ReadRecord(conn, sh, in, rN, &rRec) },
		write: func(d []byte) error { return snell6WriteRecord(conn, sh, out, wN, &wRec, true, d) },
		fin:   func() error { return snell6WriteRecord(conn, sh, out, wN, &wRec, true, nil) },
	}, selfPort)
}

// serveOrigin is a small HTTP origin the W2 gate drives through every TCP
// transport. Bodies are content, not byte counts: a fixed marker, a
// deterministic 2 MiB ramp, an upload digester, and per-request markers for
// concurrent clients.
func serveOrigin(port string) error {
	mux := http.NewServeMux()
	mux.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
		io.WriteString(w, "SHADOWCORE-ORIGIN-OK\n")
	})
	mux.HandleFunc("/big", func(w http.ResponseWriter, r *http.Request) {
		// n bytes of a repeating counter ramp: any byte's value is position
		// mod 251, so a caller can verify the whole body byte-for-byte. The
		// size travels in the query so the gate decides what "large" means.
		n := uint64(2 << 20)
		if q := r.URL.Query().Get("n"); q != "" {
			v, err := strconv.ParseUint(q, 10, 24)
			if err != nil {
				http.Error(w, "bad n", http.StatusBadRequest)
				return
			}
			n = v
		}
		w.Header().Set("Content-Length", strconv.FormatUint(n, 10))
		buf := make([]byte, 32*1024)
		var pos uint64
		for left := n; left > 0; {
			n := uint64(len(buf))
			if n > left {
				n = left
			}
			for i := uint64(0); i < n; i++ {
				buf[i] = byte((pos + i) % 251)
			}
			if _, err := w.Write(buf[:n]); err != nil {
				return
			}
			pos += n
			left -= n
		}
	})
	mux.HandleFunc("/upload", func(w http.ResponseWriter, r *http.Request) {
		sum := sha256.New()
		n, err := io.Copy(sum, r.Body)
		if err != nil {
			http.Error(w, err.Error(), http.StatusBadRequest)
			return
		}
		fmt.Fprintf(w, "UPLOAD-SHA256:%x %d\n", sum.Sum(nil), n)
	})
	mux.HandleFunc("/mark/", func(w http.ResponseWriter, r *http.Request) {
		fmt.Fprintf(w, "MARK-%s-SHADOWCORE-OK\n", strings.TrimPrefix(r.URL.Path, "/mark/"))
	})
	ln, err := net.Listen("tcp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	fmt.Printf("listening %s http origin\n", ln.Addr().String())
	return http.Serve(ln, mux)
}

// serveEof reads a connection until the client half-closes, then answers with
// the digest and byte count of everything it saw. It exists to check that a
// transport delivers a client's FIN only after all of its data.
func serveEof(port string) error {
	ln, err := net.Listen("tcp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	fmt.Printf("listening %s eof\n", ln.Addr().String())
	for {
		conn, err := ln.Accept()
		if err != nil {
			return err
		}
		go func() {
			defer conn.Close()
			sum := sha256.New()
			n, err := io.Copy(sum, conn)
			if err != nil {
				fmt.Fprintf(os.Stderr, "eof: %v\n", err)
				return
			}
			fmt.Fprintf(conn, "EOF-SHA256:%x %d\n", sum.Sum(nil), n)
		}()
	}
}

// serveAmneziaWG is serveWireGuard over amneziawg-go — the independent AWG
// peer. `awgConf` is a UAPI fragment of jc/jmin/jmax/s_i/h_i/i_i lines that
// mirrors the client's `obfsParam` JSON.
func serveAmneziaWG(port, privB64, peerPubB64, ipCIDR, dnsName, awgConf string) error {
	prefix, err := netip.ParsePrefix(ipCIDR)
	if err != nil {
		return fmt.Errorf("awg: bad -wg-ip %q: %w", ipCIDR, err)
	}
	privRaw, err := base64.StdEncoding.DecodeString(privB64)
	if err != nil || len(privRaw) != 32 {
		return fmt.Errorf("awg: -wg-priv must be base64 x25519")
	}
	pubRaw, err := base64.StdEncoding.DecodeString(peerPubB64)
	if err != nil || len(pubRaw) != 32 {
		return fmt.Errorf("awg: -wg-pub must be base64 x25519")
	}
	tun, nstack, err := awgnetstack.CreateNetTUN([]netip.Addr{prefix.Addr()}, nil, 1420)
	if err != nil {
		return fmt.Errorf("awg: netstack: %w", err)
	}
	dev := awgdevice.NewDevice(tun, awgconn.NewDefaultBind(), awgdevice.NewLogger(awgdevice.LogLevelVerbose, "awg-peer "))
	conf := fmt.Sprintf("private_key=%s\nlisten_port=%s\n%s\npublic_key=%s\nallowed_ip=0.0.0.0/0\nallowed_ip=::/0\n",
		hex.EncodeToString(privRaw), port, awgConf, hex.EncodeToString(pubRaw))
	if err := dev.IpcSet(conf); err != nil {
		return fmt.Errorf("awg: ipc: %w", err)
	}
	if err := dev.Up(); err != nil {
		return fmt.Errorf("awg: up: %w", err)
	}
	ip := prefix.Addr()

	go func() {
		ln, err := nstack.ListenTCP(&net.TCPAddr{IP: ip.AsSlice(), Port: 80})
		if err != nil {
			fmt.Fprintf(os.Stderr, "awg: origin listen: %v\n", err)
			return
		}
		mux := http.NewServeMux()
		mux.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
			io.WriteString(w, "SHADOWCORE-ORIGIN-OK\n")
		})
		if err := http.Serve(ln, mux); err != nil {
			fmt.Fprintf(os.Stderr, "awg: origin: %v\n", err)
		}
	}()

	go func() {
		uc, err := nstack.ListenUDP(&net.UDPAddr{IP: ip.AsSlice(), Port: 15353})
		if err != nil {
			fmt.Fprintf(os.Stderr, "awg: udp listen: %v\n", err)
			return
		}
		buf := make([]byte, 2048)
		for {
			n, raddr, err := uc.ReadFrom(buf)
			if err != nil {
				return
			}
			uc.WriteTo(buf[:n], raddr)
		}
	}()

	if dnsName != "" {
		go func() {
			dc, err := nstack.ListenUDP(&net.UDPAddr{IP: ip.AsSlice(), Port: 53})
			if err != nil {
				fmt.Fprintf(os.Stderr, "awg: dns listen: %v\n", err)
				return
			}
			buf := make([]byte, 2048)
			for {
				n, raddr, err := dc.ReadFrom(buf)
				if err != nil {
					return
				}
				if resp := wgDNSAnswer(buf[:n], dnsName, ip); resp != nil {
					dc.WriteTo(resp, raddr)
				}
			}
		}()
	}
	fmt.Printf("awg peer listening :%s ip=%s\n", port, ip.String())
	select {}
}

// serveWireGuard is the independent peer for the WireGuard backend: a real
// wireguard-go device bound to a gVisor netstack TUN, so TCP/UDP flows that
// arrive through the tunnel are terminated by a userspace stack we did not
// write. Inside the tunnel it serves the same HTTP origin, a UDP echo, and a
// minimal DNS responder for the configured name.
func serveWireGuard(port, privB64, peerPubB64, ipCIDR, dnsName string) error {
	prefix, err := netip.ParsePrefix(ipCIDR)
	if err != nil {
		return fmt.Errorf("wg: bad -wg-ip %q: %w", ipCIDR, err)
	}
	privRaw, err := base64.StdEncoding.DecodeString(privB64)
	if err != nil || len(privRaw) != 32 {
		return fmt.Errorf("wg: -wg-priv must be base64 x25519")
	}
	pubRaw, err := base64.StdEncoding.DecodeString(peerPubB64)
	if err != nil || len(pubRaw) != 32 {
		return fmt.Errorf("wg: -wg-pub must be base64 x25519")
	}
	tun, nstack, err := netstack.CreateNetTUN([]netip.Addr{prefix.Addr()}, nil, 1420)
	if err != nil {
		return fmt.Errorf("wg: netstack: %w", err)
	}
	dev := device.NewDevice(tun, conn.NewDefaultBind(), device.NewLogger(device.LogLevelError, "wg-peer "))
	conf := fmt.Sprintf("private_key=%s\nlisten_port=%s\npublic_key=%s\nallowed_ip=0.0.0.0/0\nallowed_ip=::/0\n",
		hex.EncodeToString(privRaw), port, hex.EncodeToString(pubRaw))
	if err := dev.IpcSet(conf); err != nil {
		return fmt.Errorf("wg: ipc: %w", err)
	}
	if err := dev.Up(); err != nil {
		return fmt.Errorf("wg: up: %w", err)
	}
	ip := prefix.Addr()

	// The same origin the host-side peer serves, terminated by gVisor.
	go func() {
		ln, err := nstack.ListenTCP(&net.TCPAddr{IP: ip.AsSlice(), Port: 80})
		if err != nil {
			fmt.Fprintf(os.Stderr, "wg: origin listen: %v\n", err)
			return
		}
		mux := http.NewServeMux()
		mux.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
			io.WriteString(w, "SHADOWCORE-ORIGIN-OK\n")
		})
		if err := http.Serve(ln, mux); err != nil {
			fmt.Fprintf(os.Stderr, "wg: origin: %v\n", err)
		}
	}()

	// UDP echo inside the tunnel.
	go func() {
		uc, err := nstack.ListenUDP(&net.UDPAddr{IP: ip.AsSlice(), Port: 15353})
		if err != nil {
			fmt.Fprintf(os.Stderr, "wg: udp listen: %v\n", err)
			return
		}
		buf := make([]byte, 2048)
		for {
			n, raddr, err := uc.ReadFrom(buf)
			if err != nil {
				return
			}
			uc.WriteTo(buf[:n], raddr)
		}
	}()

	// Minimal DNS responder: answers A queries for dnsName with the peer's own
	// address — enough to prove the client resolves through the tunnel.
	if dnsName != "" {
		go func() {
			dc, err := nstack.ListenUDP(&net.UDPAddr{IP: ip.AsSlice(), Port: 53})
			if err != nil {
				fmt.Fprintf(os.Stderr, "wg: dns listen: %v\n", err)
				return
			}
			buf := make([]byte, 2048)
			for {
				n, raddr, err := dc.ReadFrom(buf)
				if err != nil {
					return
				}
				if resp := wgDNSAnswer(buf[:n], dnsName, ip); resp != nil {
					dc.WriteTo(resp, raddr)
				}
			}
		}()
	}
	fmt.Printf("wg peer listening :%s ip=%s\n", port, ip.String())
	select {}
}

// wgDNSAnswer builds a minimal A-record answer for name → ip. Returns nil for
// anything it cannot serve — the query simply goes unanswered.
func wgDNSAnswer(query []byte, name string, ip netip.Addr) []byte {
	if len(query) < 12 || query[2]&0x80 != 0 {
		return nil // not a query
	}
	// Walk the question section to its end.
	qend := 12
	for qend < len(query) {
		l := int(query[qend])
		qend += 1 + l
		if l == 0 {
			break
		}
	}
	if qend+4 > len(query) {
		return nil
	}
	qlabels := query[12:qend]
	qend += 4 // qtype + qclass

	// Only serve the configured name; compare label-serialised forms.
	var want []byte
	for _, label := range strings.Split(strings.TrimSuffix(name, "."), ".") {
		want = append(want, byte(len(label)))
		want = append(want, label...)
	}
	want = append(want, 0)
	if !bytes.Equal(qlabels, want) {
		return nil
	}

	var out []byte
	out = append(out, query[:2]...)             // id
	out = append(out, 0x81, 0x80)               // qr|ra, noerror
	out = append(out, query[4], query[5], 0, 0) // qd=1 an=0→1
	out[7] = 1                                  // ancount=1
	out = append(out, 0, 0, 0, 0)               // ns=0 ar=0
	out = append(out, query[12:qend]...)        // question
	out = append(out, 0xC0, 0x0C)               // name ptr
	out = append(out, 0, 1, 0, 1)               // A IN
	out = append(out, 0, 0, 0, 60)              // ttl 60
	out = append(out, 0, 4)                     // rdlen
	out = append(out, ip.AsSlice()...)          // rdata
	return out
}

// ---------------------------------------------------------------------------
// SSH server peer (golang.org/x/crypto/ssh) — the independent counterpart for
// the cloned ssh_session client. Password + publickey auth, direct-tcpip
// forwarding, and an in-process BadVPN-udpgw responder on channels opened to
// 127.0.0.1:7300.
// ---------------------------------------------------------------------------

func serveSSH(port, user, pass, pubFile, gwDialect string) error {
	_, hk, err := ed25519.GenerateKey(rand.Reader)
	if err != nil {
		return err
	}
	signer, err := ssh.NewSignerFromKey(hk)
	if err != nil {
		return err
	}
	var authed ssh.PublicKey
	if pubFile != "" {
		raw, err := os.ReadFile(pubFile)
		if err != nil {
			return err
		}
		authed, _, _, _, err = ssh.ParseAuthorizedKey(raw)
		if err != nil {
			return fmt.Errorf("ssh pub: %w", err)
		}
	}
	cfg := &ssh.ServerConfig{
		PasswordCallback: func(c ssh.ConnMetadata, p []byte) (*ssh.Permissions, error) {
			if user != "" && c.User() == user && string(p) == pass {
				return nil, nil
			}
			return nil, fmt.Errorf("bad password")
		},
		PublicKeyCallback: func(c ssh.ConnMetadata, k ssh.PublicKey) (*ssh.Permissions, error) {
			if authed != nil && bytes.Equal(k.Marshal(), authed.Marshal()) {
				return nil, nil
			}
			return nil, fmt.Errorf("unknown key")
		},
	}
	cfg.AddHostKey(signer)
	ln, err := net.Listen("tcp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	hkSum := sha256.Sum256(signer.PublicKey().Marshal())
	fmt.Printf("ssh hostkey pin %s\n", base64.StdEncoding.EncodeToString(hkSum[:]))
	fmt.Printf("ssh listening %s gw=%q\n", ln.Addr(), gwDialect)
	for {
		c, err := ln.Accept()
		if err != nil {
			return err
		}
		go sshConn(c, cfg, gwDialect)
	}
}

type sshOpenExtra struct {
	DestAddr string
	DestPort uint32
	OrigAddr string
	OrigPort uint32
}

func sshConn(c net.Conn, cfg *ssh.ServerConfig, gwDialect string) {
	sconn, chans, reqs, err := ssh.NewServerConn(c, cfg)
	if err != nil {
		fmt.Fprintf(os.Stderr, "ssh handshake: %v\n", err)
		return
	}
	defer sconn.Close()
	go func() {
		for r := range reqs {
			// Answer keepalive@openssh.com et al.; no payloads needed.
			if r.WantReply {
				r.Reply(true, nil)
			}
		}
	}()
	for ch := range chans {
		if ch.ChannelType() != "direct-tcpip" {
			ch.Reject(ssh.UnknownChannelType, "only direct-tcpip")
			continue
		}
		var x sshOpenExtra
		if err := ssh.Unmarshal(ch.ExtraData(), &x); err != nil {
			ch.Reject(ssh.ConnectionFailed, "bad open payload")
			continue
		}
		go sshChannel(ch, x, gwDialect)
	}
}

func sshChannel(ch ssh.NewChannel, x sshOpenExtra, gwDialect string) {
	if x.DestAddr == "127.0.0.1" && x.DestPort == 7300 && gwDialect != "" {
		sc, reqs, err := ch.Accept()
		if err != nil {
			return
		}
		go ssh.DiscardRequests(reqs)
		if gwDialect == "2" {
			udpgwServe(sc, true)
		} else {
			udpgwServe(sc, false)
		}
		return
	}
	dst, err := net.DialTimeout("tcp", net.JoinHostPort(x.DestAddr, strconv.Itoa(int(x.DestPort))), 10*time.Second)
	if err != nil {
		ch.Reject(ssh.ConnectionFailed, err.Error())
		return
	}
	sc, reqs, err := ch.Accept()
	if err != nil {
		dst.Close()
		return
	}
	go ssh.DiscardRequests(reqs)
	go func() {
		io.Copy(dst, sc)
		if tc, ok := dst.(*net.TCPConn); ok {
			tc.CloseWrite()
		}
	}()
	go func() {
		io.Copy(sc, dst)
		sc.Close()
	}()
}

// udpgwServe answers BadVPN-udpgw frames on the channel. v1:
// [len:2LE][flags][connid:2LE][addr][port:2BE][payload] — flags&8 = IPv6.
// v2: [len:2BE][flags][connid:2LE][atyp][addr][port:2BE][payload] — atyp
// 1=v4, 4=v6, 3=len+domain. Replies echo the connid and carry the UDP
// responder's source address. A frame to 8.8.8.8:53 gets a synthetic DNS
// answer pointing at loopback, so the client's DNS-fallback path resolves
// onto the local echo service hermetically.
func udpgwServe(ch ssh.Channel, v2 bool) {
	defer ch.Close()
	type gwConn struct {
		c *net.UDPConn
	}
	conns := map[uint16]*net.UDPConn{}
	defer func() {
		for _, c := range conns {
			c.Close()
		}
	}()
	readExactly := func(n int) ([]byte, error) {
		b := make([]byte, n)
		_, err := io.ReadFull(ch, b)
		return b, err
	}
	writeFrame := func(connid uint16, flags byte, addr []byte, port uint16, atyp byte, payload []byte) {
		var hdr []byte
		var ln int
		if v2 {
			ln = 1 + 2 + 1 + len(addr) + 2 + len(payload)
			hdr = []byte{byte(ln >> 8), byte(ln), flags, byte(connid), byte(connid >> 8), atyp}
		} else {
			ln = 1 + 2 + len(addr) + 2 + len(payload)
			hdr = []byte{byte(ln), byte(ln >> 8), flags, byte(connid), byte(connid >> 8)}
		}
		var pb [2]byte
		binary.BigEndian.PutUint16(pb[:], port)
		msg := append(append(append(hdr, addr...), pb[:]...), payload...)
		ch.Write(msg)
	}
	for {
		lb, err := readExactly(2)
		if err != nil {
			return
		}
		var ln int
		if v2 {
			ln = int(binary.BigEndian.Uint16(lb))
		} else {
			ln = int(binary.LittleEndian.Uint16(lb))
		}
		body, err := readExactly(ln)
		if err != nil {
			return
		}
		flags := body[0]
		connid := binary.LittleEndian.Uint16(body[1:3])
		rest := body[3:]
		var dstIP net.IP
		var dom string
		if v2 {
			atyp := rest[0]
			rest = rest[1:]
			switch atyp {
			case 1:
				dstIP = net.IP(rest[:4])
				rest = rest[4:]
			case 4:
				dstIP = net.IP(rest[:16])
				rest = rest[16:]
			case 3:
				dl := int(rest[0])
				dom = string(rest[1 : 1+dl])
				rest = rest[1+dl:]
			default:
				continue
			}
		} else {
			if flags&8 != 0 {
				dstIP = net.IP(rest[:16])
				rest = rest[16:]
			} else {
				dstIP = net.IP(rest[:4])
				rest = rest[4:]
			}
		}
		port := binary.BigEndian.Uint16(rest[:2])
		payload := rest[2:]

		// DNS shortcut: answer locally, pointing the host at loopback.
		if dstIP.String() == "8.8.8.8" && port == 53 {
			ans := sshDNSAnswer(payload, net.ParseIP("127.0.0.1").To4())
			if ans == nil {
				continue
			}
			var dnsFlags byte = 4
			if v2 {
				dnsFlags |= 2
			}
			writeFrame(0, dnsFlags, []byte{8, 8, 8, 8}, 53, 1, ans)
			continue
		}
		var addr *net.UDPAddr
		if dom != "" {
			ip, err := net.ResolveIPAddr("ip", dom)
			if err != nil {
				continue
			}
			addr = &net.UDPAddr{IP: ip.IP, Port: int(port)}
		} else {
			addr = &net.UDPAddr{IP: dstIP, Port: int(port)}
		}
		uc := conns[connid]
		if uc == nil {
			var err error
			uc, err = net.ListenUDP("udp", &net.UDPAddr{IP: net.ParseIP("127.0.0.1")})
			if err != nil {
				continue
			}
			conns[connid] = uc
			go func(id uint16, sock *net.UDPConn) {
				buf := make([]byte, 65536)
				for {
					n, src, err := sock.ReadFromUDP(buf)
					if err != nil {
						return
					}
					var ab []byte
					var fl byte
					var at byte = 1
					if v2 {
						// The cloned parser drops v2 frames without bit 1 set.
						fl = 2
					}
					if v4 := src.IP.To4(); v4 != nil {
						ab = v4
					} else {
						ab = src.IP.To16()
						at = 4
						if !v2 {
							fl = 8
						}
					}
					writeFrame(id, fl, ab, uint16(src.Port), at, buf[:n])
				}
			}(connid, uc)
		}
		uc.WriteToUDP(payload, addr)
	}
}

// sshDNSAnswer builds an A-record answer pointing at ip for the query's
// first question — mirrors wgDNSAnswer but keeps the question bytes.
func sshDNSAnswer(query []byte, ip net.IP) []byte {
	if len(query) < 12 || query[2]&0x80 != 0 {
		return nil
	}
	qend := 12
	for qend < len(query) {
		l := int(query[qend])
		qend += 1 + l
		if l == 0 {
			break
		}
	}
	if qend+4 > len(query) {
		return nil
	}
	qend += 4
	var out []byte
	out = append(out, query[:2]...)
	out = append(out, 0x81, 0x80)
	out = append(out, query[4], query[5], 0, 1, 0, 0, 0, 0)
	out = append(out, query[12:qend]...)
	out = append(out, 0xC0, 0x0C)
	out = append(out, 0, 1, 0, 1)
	out = append(out, 0, 0, 0, 60)
	out = append(out, 0, 4)
	out = append(out, ip.To4()...)
	return out
}

// ---------------------------------------------------------------------------
// MASQUE CONNECT-IP peer — quic-go HTTP/3 (extended CONNECT +
// `:protocol: cf-connect-ip` + capsule-protocol + RFC 9297 datagrams) and an
// x/net/http2 fallback (CONNECT + `cf-connect-proto` + capsule DATA). The IP
// side is gVisor netstack — a real TCP/IP stack we did not write, so replies
// carry genuine sequence/checksum correctness.
// ---------------------------------------------------------------------------

// masqueTunServices stands up the tunnel-side endpoints on the netstack host:
// the same origin marker, UDP echo, and DNS responder the WG peer serves.
func masqueTunServices(nstack *netstack.Net, ip netip.Addr, dnsName string) {
	go func() {
		ln, err := nstack.ListenTCP(&net.TCPAddr{IP: ip.AsSlice(), Port: 80})
		if err != nil {
			fmt.Fprintf(os.Stderr, "masque: origin listen: %v\n", err)
			return
		}
		mux := http.NewServeMux()
		mux.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
			io.WriteString(w, "SHADOWCORE-ORIGIN-OK\n")
		})
		mux.HandleFunc("/big", func(w http.ResponseWriter, r *http.Request) {
			w.Header().Set("Content-Length", "8388608")
			blk := make([]byte, 251*4)
			for i := range blk {
				blk[i] = byte(i % 251)
			}
			for written := 0; written < 8*1024*1024; {
				n := len(blk)
				if rem := 8*1024*1024 - written; rem < n {
					n = rem
				}
				m, err := w.Write(blk[:n])
				written += m
				if err != nil {
					return
				}
			}
		})
		http.Serve(ln, mux)
	}()
	go func() {
		uc, err := nstack.ListenUDP(&net.UDPAddr{IP: ip.AsSlice(), Port: 15353})
		if err != nil {
			return
		}
		buf := make([]byte, 2048)
		for {
			n, raddr, err := uc.ReadFrom(buf)
			if err != nil {
				return
			}
			uc.WriteTo(buf[:n], raddr)
		}
	}()
	if dnsName != "" {
		go func() {
			dc, err := nstack.ListenUDP(&net.UDPAddr{IP: ip.AsSlice(), Port: 53})
			if err != nil {
				return
			}
			buf := make([]byte, 2048)
			for {
				n, raddr, err := dc.ReadFrom(buf)
				if err != nil {
					return
				}
				if resp := wgDNSAnswer(buf[:n], dnsName, ip); resp != nil {
					dc.WriteTo(resp, raddr)
				}
			}
		}()
	}
}

// masqueCert mints the peer's TLS identity and prints its SPKI as base64 —
// the value the client's `publicKey` pin compares (`masque_tls_verify_peer_public_key`).
func masqueCert() (tls.Certificate, []byte) {
	key, err := ecdsa.GenerateKey(elliptic.P256(), rand.Reader)
	if err != nil {
		panic(err)
	}
	tpl := &x509.Certificate{
		SerialNumber:          big.NewInt(1),
		Subject:               pkix.Name{CommonName: "masque-peer"},
		NotBefore:             time.Now().Add(-time.Hour),
		NotAfter:              time.Now().Add(24 * time.Hour),
		KeyUsage:              x509.KeyUsageDigitalSignature | x509.KeyUsageCertSign,
		ExtKeyUsage:           []x509.ExtKeyUsage{x509.ExtKeyUsageServerAuth},
		BasicConstraintsValid: true,
		IsCA:                  true,
	}
	der, err := x509.CreateCertificate(rand.Reader, tpl, tpl, &key.PublicKey, key)
	if err != nil {
		panic(err)
	}
	leaf, _ := x509.ParseCertificate(der)
	return tls.Certificate{Certificate: [][]byte{der}, PrivateKey: key, Leaf: leaf},
		leaf.RawSubjectPublicKeyInfo
}

// mqDatagram encodes `varint(0) || pkt` — quic-go's sendDatagram prepends
// the quarter-stream id itself, so the caller supplies context+payload only.
func mqDatagram(qsid uint64, pkt []byte) []byte {
	_ = qsid
	d := quicvarint.Append(nil, 0)
	return append(d, pkt...)
}

// mqDatagramPayload strips the qsid+context prefix; -1 qsid accepts any
// stream (we record the client's chosen qsid on the first datagram).
func mqDatagramPayload(wantQsid *uint64, d []byte) []byte {
	ctx, n, err := quicvarint.Parse(d)
	if err != nil || ctx != 0 {
		return nil
	}
	return d[n:]
}

// mqCapsules pops complete `[varint type][varint len][payload]` capsules off
// buf, keeping residue — mirrors `sub_100448A1C`.
func mqCapsules(buf *[]byte, fn func(typ uint64, payload []byte)) {
	for {
		typ, n1, err := quicvarint.Parse(*buf)
		if err != nil {
			return
		}
		l, n2, err := quicvarint.Parse((*buf)[n1:])
		if err != nil {
			return
		}
		end := n1 + n2 + int(l)
		if len(*buf) < end {
			return
		}
		fn(typ, (*buf)[n1+n2:end])
		*buf = (*buf)[end:]
	}
}

func mqCapsule(typ uint64, payload []byte) []byte {
	c := quicvarint.Append(nil, typ)
	c = quicvarint.Append(c, uint64(len(payload)))
	return append(c, payload...)
}

// masquePumpTun reads netstack outbound packets and hands them to `emit`.
func masquePumpTun(tun tunDevice, emit func(pkt []byte)) {
	buf := [][]byte{make([]byte, 2048)}
	sizes := make([]int, 1)
	for {
		n, err := tun.Read(buf, sizes, 0)
		if err != nil {
			return
		}
		for i := 0; i < n; i++ {
			emit(buf[i][:sizes[i]])
		}
	}
}

type tunDevice interface {
	Read(buf [][]byte, sizes []int, offset int) (int, error)
	Write(buf [][]byte, offset int) (int, error)
}

// serveMasqueH3 is the HTTP/3 peer: extended CONNECT `cf-connect-ip` with
// capsule-protocol and H3 datagrams carrying raw IP packets to netstack.
func serveMasqueH3(port, ipCIDR, dnsName string) error {
	ip, err := netip.ParseAddr(ipCIDR)
	if err != nil {
		return fmt.Errorf("masque: bad -masque-ip: %w", err)
	}
	cert, spki := masqueCert()
	udpLn, err := net.ListenUDP("udp", &net.UDPAddr{Port: mustPort(port)})
	if err != nil {
		return err
	}
	tlsConf := &tls.Config{
		Certificates: []tls.Certificate{cert},
		NextProtos:   []string{"h3"},
		ClientAuth:   tls.RequestClientCert, // exercise the client's mTLS path
	}
	qln, err := quic.ListenEarly(udpLn, tlsConf, &quic.Config{EnableDatagrams: true})
	if err != nil {
		return err
	}
	mux := http.NewServeMux()
	mux.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
		// The binary's contract: CONNECT + :protocol cf-connect-ip +
		// Capsule-Protocol ?1. Anything else gets refused.
		if r.Method != http.MethodConnect || r.Proto != "cf-connect-ip" {
			w.WriteHeader(http.StatusMethodNotAllowed)
			return
		}
		if r.Header.Get(http3.CapsuleProtocolHeader) != "?1" {
			w.WriteHeader(http.StatusBadRequest)
			return
		}
		w.Header().Set(http3.CapsuleProtocolHeader, "?1")
		w.WriteHeader(http.StatusOK)
		str, ok := w.(http3.HTTPStreamer)
		if !ok {
			return
		}
		s := str.HTTPStream()
		fmt.Fprintf(os.Stderr, "masque h3: connect from %s path=%s\n", r.RemoteAddr, r.URL.Path)
		go serveMasqueH3Conn(s, ip, dnsName)
	})
	srv := &http3.Server{Handler: mux, EnableDatagrams: true}
	fmt.Printf("masque h3 peer listening udp:%s ip=%s masque-spki=%s\n", port, ip, base64.StdEncoding.EncodeToString(spki))
	return srv.ServeListener(qln)
}

func serveMasqueH3Conn(s *http3.Stream, ip netip.Addr, dnsName string) {
	ctx := context.Background()
	// One netstack per conn: parallel sessions must not share a tun reader.
	tun, nstack, err := netstack.CreateNetTUN([]netip.Addr{ip}, nil, 1400)
	if err != nil {
		return
	}
	defer tun.Close()
	masqueTunServices(nstack, ip, dnsName)
	var qsid uint64 = ^uint64(0)
	// tun -> datagram.
	go masquePumpTun(tun, func(pkt []byte) {
		q := qsid
		if q == ^uint64(0) {
			q = 0 // client bidi stream 0 -> quarter id 0
		}
		if err := s.SendDatagram(mqDatagram(q, pkt)); err != nil {
			fmt.Fprintf(os.Stderr, "masque h3: send datagram %dB: %v\n", len(pkt), err)
		}
	})
	// stream DATA -> capsules (route advertisement, etc.).
	go func() {
		buf := make([]byte, 4096)
		var cap []byte
		for {
			n, err := s.Read(buf)
			if n > 0 {
				cap = append(cap, buf[:n]...)
				mqCapsules(&cap, func(typ uint64, payload []byte) {
					if typ == 3 {
						fmt.Fprintf(os.Stderr, "masque h3: route-advertisement %d bytes\n", len(payload))
					} else if typ == 0 {
						tun.Write([][]byte{payload}, 0)
					}
				})
			}
			if err != nil {
				return
			}
		}
	}()
	// datagram -> tun.
	for {
		d, err := s.ReceiveDatagram(ctx)
		if err != nil {
			return
		}
		if pkt := mqDatagramPayload(&qsid, d); pkt != nil {
			tun.Write([][]byte{pkt}, 0)
		} else {
			fmt.Fprintf(os.Stderr, "masque h3: dropped datagram %dB\n", len(d))
		}
	}
}

// serveMasqueH2 is the HTTP/2 fallback peer: CONNECT +
// `cf-connect-proto: cf-connect-ip`, DATA frames carry type-0 capsules.
func serveMasqueH2(port, ipCIDR, dnsName string) error {
	ip, err := netip.ParseAddr(ipCIDR)
	if err != nil {
		return fmt.Errorf("masque: bad -masque-ip: %w", err)
	}
	cert, spki := masqueCert()
	tcpLn, err := net.Listen("tcp", ":"+port)
	if err != nil {
		return err
	}
	tlsLn := tls.NewListener(tcpLn, &tls.Config{
		Certificates: []tls.Certificate{cert},
		NextProtos:   []string{"h2"},
		ClientAuth:   tls.RequestClientCert,
	})
	// CONNECT authority-form has an empty URL path — a ServeMux never matches
	// it, so the check runs in a bare HandlerFunc instead.
	handler := http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if r.Method != http.MethodConnect || r.ProtoMajor != 2 ||
			r.Header.Get("Cf-Connect-Proto") != "cf-connect-ip" {
			w.WriteHeader(http.StatusMethodNotAllowed)
			return
		}
		w.WriteHeader(http.StatusOK)
		fl, _ := w.(http.Flusher)
		if fl != nil {
			fl.Flush()
		}
		fmt.Fprintf(os.Stderr, "masque h2: connect from %s\n", r.RemoteAddr)
		// One netstack per conn: parallel sessions must not share a reader.
		tundev, nstack, err := netstack.CreateNetTUN([]netip.Addr{ip}, nil, 1400)
		if err != nil {
			return
		}
		defer tundev.Close()
		masqueTunServices(nstack, ip, dnsName)
		// tun -> capsule(0, pkt) as DATA + flush.
		go masquePumpTun(tundev, func(pkt []byte) {
			if _, err := w.Write(mqCapsule(0, pkt)); err == nil && fl != nil {
				fl.Flush()
			}
		})
		// DATA -> capsules -> tun.
		buf := make([]byte, 4096)
		var cap []byte
		for {
			n, err := r.Body.Read(buf)
			if n > 0 {
				cap = append(cap, buf[:n]...)
				mqCapsules(&cap, func(typ uint64, payload []byte) {
					if typ == 0 {
						tundev.Write([][]byte{payload}, 0)
					} else if typ == 3 {
						fmt.Fprintf(os.Stderr, "masque h2: route-advertisement %d bytes\n", len(payload))
					}
				})
			}
			if err != nil {
				break
			}
		}
	})
	srv := &http.Server{Handler: handler}
	http2.ConfigureServer(srv, &http2.Server{})
	fmt.Printf("masque h2 peer listening tcp:%s ip=%s masque-spki=%s\n", port, ip, base64.StdEncoding.EncodeToString(spki))
	return srv.Serve(tlsLn)
}

func mustPort(s string) int {
	n, err := strconv.Atoi(s)
	if err != nil {
		panic(err)
	}
	return n
}

// --- sudoku ------------------------------------------------------------------
// The peer is the upstream SUDOKU-ASCII/sudoku server stack (apis +
// pkg/obfs/sudoku): its own table builder, obfs codec, record layer, KIP and
// httpmask transports — nothing is shared with the Rust side. Only the
// post-handshake intent dispatch (KIP type → open/mux/uot) and the
// SOCKS-style target decode are reimplemented here, because upstream keeps
// them under internal/.

type sudokuPeerOpts struct {
	key, method, table, custom, mask, pathRoot string
	pure                                       bool
	padMin, padMax                             int
}

func sudokuPeerConfig(o sudokuPeerOpts) (*apis.ProtocolConfig, error) {
	cfg := &apis.ProtocolConfig{
		Key:                     o.key,
		AEADMethod:              o.method,
		PaddingMin:              o.padMin,
		PaddingMax:              o.padMax,
		EnablePureDownlink:      o.pure,
		HandshakeTimeoutSeconds: 10,
		HTTPMaskPathRoot:        o.pathRoot,
	}
	if o.custom != "" {
		var pats []string
		for _, p := range strings.Split(o.custom, ",") {
			if p = strings.TrimSpace(p); p != "" {
				pats = append(pats, p)
			}
		}
		ts, err := sudokuobfs.NewTableSet(o.key, o.table, pats)
		if err != nil {
			return nil, err
		}
		cfg.Tables = ts.Tables
	} else {
		cfg.Table = sudokuobfs.NewTable(o.key, o.table)
		if cfg.Table == nil {
			return nil, fmt.Errorf("sudoku: bad table mode %q", o.table)
		}
	}
	switch o.mask {
	case "off", "":
		cfg.DisableHTTPMask = true
	case "legacy":
		// DisableHTTPMask stays false and HTTPMaskMode is not a tunnel
		// transport, so NewHTTPMaskTunnelServer delegates to
		// ServerHandshakeAuto, which auto-detects the one-shot header.
	case "ws", "stream", "poll", "auto":
		cfg.HTTPMaskMode = o.mask
	default:
		return nil, fmt.Errorf("sudoku: unknown -sudoku-mask %q", o.mask)
	}
	if err := cfg.Validate(); err != nil {
		return nil, err
	}
	return cfg, nil
}

// sudokuReadKIP parses one KIP control message off a tunnel conn:
// "kip" ‖ type:u8 ‖ BE16(len) ‖ payload. KeepAlive frames are skipped, like
// upstream's readFirstSessionMessage. Dispatch glue only — the crypto below
// it is all upstream.
func sudokuReadKIP(r io.Reader) (byte, []byte, error) {
	var hdr [6]byte
	for {
		if _, err := io.ReadFull(r, hdr[:]); err != nil {
			return 0, nil, err
		}
		if string(hdr[:3]) != "kip" {
			return 0, nil, fmt.Errorf("sudoku: bad kip magic")
		}
		n := int(binary.BigEndian.Uint16(hdr[4:6]))
		payload := make([]byte, n)
		if _, err := io.ReadFull(r, payload); err != nil {
			return 0, nil, err
		}
		if hdr[3] == 0x14 { // KeepAlive
			continue
		}
		return hdr[3], payload, nil
	}
}

// sudokuReadAddr decodes a SOCKS5-style address: atyp ‖ addr ‖ BE16(port).
func sudokuReadAddr(p []byte) (string, error) {
	if len(p) < 1 {
		return "", fmt.Errorf("sudoku: short address")
	}
	var host string
	rest := p[1:]
	switch p[0] {
	case 1:
		if len(rest) < 4 {
			return "", fmt.Errorf("sudoku: short ipv4")
		}
		host = net.IP(rest[:4]).String()
		rest = rest[4:]
	case 3:
		if len(rest) < 1 || len(rest) < 1+int(rest[0]) {
			return "", fmt.Errorf("sudoku: short domain")
		}
		host = string(rest[1 : 1+int(rest[0])])
		rest = rest[1+int(rest[0]):]
	case 4:
		if len(rest) < 16 {
			return "", fmt.Errorf("sudoku: short ipv6")
		}
		host = "[" + net.IP(rest[:16]).String() + "]"
		rest = rest[16:]
	default:
		return "", fmt.Errorf("sudoku: bad atyp %d", p[0])
	}
	if len(rest) < 2 {
		return "", fmt.Errorf("sudoku: short port")
	}
	return net.JoinHostPort(host, strconv.Itoa(int(binary.BigEndian.Uint16(rest[:2])))), nil
}

// sudokuProxy is upstream's connutil.PipeConn: each direction CloseWrites
// its destination and CloseReads its source when it ends, which is what lets
// a Connection:close exchange terminate the tunnel cleanly.
func sudokuProxy(tunnel net.Conn, target net.Conn) {
	connutil.PipeConn(tunnel, target)
}

func serveSudoku(port string, cfg *apis.ProtocolConfig, muxMode bool) error {
	ln, err := net.Listen("tcp", "127.0.0.1:"+port)
	if err != nil {
		return err
	}
	srv := apis.NewHTTPMaskTunnelServer(cfg)
	fmt.Printf("sudoku peer listening %s method=%s mask=%s mux=%v\n",
		port, cfg.AEADMethod, cfg.HTTPMaskMode, muxMode)
	for {
		raw, err := ln.Accept()
		if err != nil {
			return err
		}
		if muxMode {
			go serveSudokuMuxConn(raw, cfg)
		} else {
			go serveSudokuAutoConn(raw, srv)
		}
	}
}

// The non-mux path: HandleConnAuto covers legacy-mask auto-detect and the ws
// transport, and returns either a TCP target (relay it) or a UoT session.
func serveSudokuAutoConn(raw net.Conn, srv *apis.HTTPMaskTunnelServer) {
	conn, target, isUoT, handled, err := srv.HandleConnAuto(raw)
	if err != nil || !handled || conn == nil {
		if conn != nil {
			conn.Close()
		} else {
			raw.Close()
		}
		if err != nil {
			fmt.Fprintf(os.Stderr, "sudoku: %v\n", err)
		}
		return
	}
	if isUoT {
		if err := apis.HandleUoT(conn); err != nil {
			fmt.Fprintf(os.Stderr, "sudoku uot: %v\n", err)
		}
		conn.Close()
		return
	}
	up, err := net.DialTimeout("tcp", target, 10*time.Second)
	if err != nil {
		fmt.Fprintf(os.Stderr, "sudoku dial %s: %v\n", target, err)
		conn.Close()
		return
	}
	sudokuProxy(conn, up)
}

// The mux path: upstream has no public auto dispatcher for KIPTypeStartMux,
// so the intent byte is read here (sudokuReadKIP) and the session handed to
// apis.HandleMuxServer, which decodes each Open's target itself.
func serveSudokuMuxConn(raw net.Conn, cfg *apis.ProtocolConfig) {
	conn, _, err := apis.ServerHandshakeFlexible(raw, cfg)
	if err != nil {
		raw.Close()
		fmt.Fprintf(os.Stderr, "sudoku mux handshake: %v\n", err)
		return
	}
	typ, payload, err := sudokuReadKIP(conn)
	if err != nil {
		conn.Close()
		return
	}
	switch typ {
	case 0x11: // KIPTypeStartMux
		onOpen := func(addr string) {
			fmt.Fprintf(os.Stderr, "sudoku mux open %s\n", addr)
		}
		dial := func(addr string) (net.Conn, error) {
			c, err := net.DialTimeout("tcp", addr, 10*time.Second)
			if err != nil {
				fmt.Fprintf(os.Stderr, "sudoku mux dial %s: %v\n", addr, err)
			}
			return c, err
		}
		if err := apis.HandleMuxWithDialer(conn, onOpen, dial); err != nil {
			fmt.Fprintf(os.Stderr, "sudoku mux: %v\n", err)
		}
		conn.Close()
	case 0x10: // KIPTypeOpenTCP — a mux-mode peer still serves plain opens.
		target, err := sudokuReadAddr(payload)
		if err != nil {
			conn.Close()
			return
		}
		up, err := net.DialTimeout("tcp", target, 10*time.Second)
		if err != nil {
			conn.Close()
			return
		}
		sudokuProxy(conn, up)
	case 0x12: // KIPTypeStartUoT
		if err := apis.HandleUoT(conn); err != nil {
			fmt.Fprintf(os.Stderr, "sudoku uot: %v\n", err)
		}
		conn.Close()
	default:
		conn.Close()
	}
}
