// quic-go interop peer for the shadowcore QUIC suite — a fully
// independent QUIC/TLS stack (quic-go + Go crypto/tls) driven by the
// Rust tests to prove cross-implementation wire interop. Modes:
//
//	client     — dial ADDR, open a stream, echo-check MSG round-trip
//	server     — listen on ADDR, echo every accepted stream until close
//	client0rtt — two dials: the first warms the session cache, the second
//	             sends MSG before handshake completion (0-RTT) and reports
//	             ConnectionState.Used0RTT
//
// The PEM bundle below is the SAME test CA/leaf/key the Rust suite pins
// (LEAF_PEM/CA_PEM/KEY_PEM in src/quic.rs) so both directions can
// authenticate like production.
package main

import (
	"context"
	"crypto/tls"
	"crypto/x509"
	"encoding/base64"
	"encoding/binary"
	"flag"
	"fmt"
	"io"
	"net"
	"net/http"
	"os"
	"time"

	"github.com/quic-go/quic-go"
	"github.com/quic-go/quic-go/http3"
)

const leafPEM = `-----BEGIN CERTIFICATE-----
MIIBazCCARGgAwIBAgIBAjAKBggqhkjOPQQDAjAdMRswGQYDVQQDExJzaGFkb3dj
b3JlLXRlc3QtY2EwHhcNMjQwMTAxMDAwMDAwWhcNNDAwMTAxMDAwMDAwWjAUMRIw
EAYDVQQDEwlxdWljLnRlc3QwWTATBgcqhkjOPQIBBggqhkjOPQMBBwNCAATtuNXD
I9HclEevXh6WsnhZKHPOobl+hNcL3G5tuI1sxbZJJa56F6O2OB52B0WCfXENn0Y4
bbEE3DYKWlVCbttIo0swSTAOBgNVHQ8BAf8EBAMCB4AwEwYDVR0lBAwwCgYIKwYB
BQUHAwEwDAYDVR0TAQH/BAIwADAUBgNVHREEDTALgglxdWljLnRlc3QwCgYIKoZI
zj0EAwIDSAAwRQIhAJB+f50gWFR3bKtEPu8e0hQeVW62EsgeeDg6HamW1tL9AiBb
uy2VGL2qDsnNBOF9Jd9j1gb+nR/sdHgCQtkHxOZMmg==
-----END CERTIFICATE-----`

const caPEM = `-----BEGIN CERTIFICATE-----
MIIBajCCARGgAwIBAgIBATAKBggqhkjOPQQDAjAdMRswGQYDVQQDExJzaGFkb3dj
b3JlLXRlc3QtY2EwHhcNMjQwMTAxMDAwMDAwWhcNNDAwMTAxMDAwMDAwWjAdMRsw
GQYDVQQDExJzaGFkb3djb3JlLXRlc3QtY2EwWTATBgcqhkjOPQIBBggqhkjOPQMB
BwNCAARLN9+frBlEkIGl0A6oyGa3c1UZMTUEAiaeQP8w8pVvr1XjNZ78Kacv1fEx
VTAlA+jMD3rInCzPnWaq368EEEjCo0IwQDAOBgNVHQ8BAf8EBAMCAoQwDwYDVR0T
AQH/BAUwAwEB/zAdBgNVHQ4EFgQU21FVDIpNWG5GMJloVv9VDg8nQtAwCgYIKoZI
zj0EAwIDRwAwRAIgWaPczfWFP5Ni+GLkl2ERysauze6Hnlppa8oUh+NL/LwCIDaW
M2M+tSC+EnnpUccsXT1eTOUMfHfYxxFXtm8ZgSIv
-----END CERTIFICATE-----`

const keyPEM = `-----BEGIN EC PRIVATE KEY-----
MHcCAQEEICKxf3mlPVeZYBbxwe/CKAOITxtXtp7jXxZrmwM1vsr4oAoGCCqGSM49
AwEHoUQDQgAE7bjVwyPR3JRHr14elrJ4WShzzqG5foTXC9xubbiNbMW2SSWuehej
tjgedgdFgn1xDZ9GOG2xBNw2ClpVQm7bSA==
-----END EC PRIVATE KEY-----`

func die(format string, a ...any) {
	fmt.Fprintf(os.Stderr, "peer: "+format+"\n", a...)
	os.Exit(2)
}

// roundTrip opens one bidirectional stream, writes msg, closes the write
// side and verifies the echo comes back byte-identical.
func roundTrip(conn *quic.Conn, msg string) error {
	ctx, cancel := context.WithTimeout(context.Background(), 60*time.Second)
	defer cancel()
	st, err := conn.OpenStreamSync(ctx)
	if err != nil {
		return fmt.Errorf("open stream: %w", err)
	}
	if _, err := st.Write([]byte(msg)); err != nil {
		return fmt.Errorf("write: %w", err)
	}
	st.Close()
	got, err := io.ReadAll(st)
	if err != nil {
		return fmt.Errorf("read echo: %w", err)
	}
	if string(got) != msg {
		return fmt.Errorf("echo mismatch: %q != %q", got, msg)
	}
	return nil
}

func clientTLS() *tls.Config {
	roots := x509.NewCertPool()
	if !roots.AppendCertsFromPEM([]byte(caPEM)) {
		die("bad CA PEM")
	}
	return &tls.Config{
		RootCAs:    roots,
		ServerName: "quic.test",
		NextProtos: []string{"hq-29"},
	}
}

// quic-go's default HandshakeIdleTimeout is 5s — under a saturated CI gate
// the peer's echo server can be starved past that before its first Initial
// answer lands, surfacing as "timeout: no recent network activity". Test
// bounds should never bite before the gate's scaled waits do.
func clientQuic(dgram bool) *quic.Config {
	return &quic.Config{
		HandshakeIdleTimeout:  60 * time.Second,
		MaxIdleTimeout:        60 * time.Second,
		KeepAlivePeriod:       5 * time.Second,
		EnableDatagrams:       dgram,
		Allow0RTT:             true,
		DisablePathMTUDiscovery: true,
	}
}

func runClient(addr, msg string) {
	ctx, cancel := context.WithTimeout(context.Background(), 90*time.Second)
	defer cancel()
	conn, err := quic.DialAddr(ctx, addr, clientTLS(), clientQuic(false))
	if err != nil {
		die("dial: %v", err)
	}
	defer conn.CloseWithError(0, "done")
	if err := roundTrip(conn, msg); err != nil {
		die("%v", err)
	}
	fmt.Println("CLIENT_OK")
}

// runClientBadALPN dials with a NextProtos the server does not offer; the
// handshake must fail with a no_application_protocol alert. Success means
// the server negotiated a protocol it should not have.
func runClientBadALPN(addr string) {
	ctx, cancel := context.WithTimeout(context.Background(), 90*time.Second)
	defer cancel()
	conf := clientTLS()
	conf.NextProtos = []string{"bogus-alpn"}
	conn, err := quic.DialAddr(ctx, addr, conf, clientQuic(false))
	if err != nil {
		fmt.Printf("REJECTED %v\n", err)
		return
	}
	_ = conn.CloseWithError(0, "unexpected")
	die("server accepted bogus ALPN")
}

func runClient0RTT(addr, msg string, require bool) {
	ctx, cancel := context.WithTimeout(context.Background(), 90*time.Second)
	defer cancel()
	conf := clientTLS()
	conf.ClientSessionCache = tls.NewLRUClientSessionCache(4)

	// Connection 1: full handshake, echo round-trip proves the link; the
	// session ticket the server pushes afterward lands in the cache.
	c1, err := quic.DialAddr(ctx, addr, conf, clientQuic(false))
	if err != nil {
		die("dial-1: %v", err)
	}
	if err := roundTrip(c1, "warm"); err != nil {
		die("warm: %v", err)
	}
	time.Sleep(400 * time.Millisecond) // let the ticket frame arrive
	if err := c1.CloseWithError(0, "done"); err != nil {
		die("close-1: %v", err)
	}

	// Connection 2: DialAddrEarly + a stream write before
	// HandshakeComplete — the bytes ride the first flight as 0-RTT.
	c2, err := quic.DialAddrEarly(ctx, addr, conf, clientQuic(false))
	if err != nil {
		die("dial-2: %v", err)
	}
	defer c2.CloseWithError(0, "done")
	st, err := c2.OpenStreamSync(ctx)
	if err != nil {
		die("open 0rtt stream: %v", err)
	}
	if _, err := st.Write([]byte(msg)); err != nil {
		die("0rtt write: %v", err)
	}
	st.Close()
	select {
	case <-c2.HandshakeComplete():
	case <-ctx.Done():
		die("handshake timeout")
	}
	used := c2.ConnectionState().Used0RTT
	got, err := io.ReadAll(st)
	if err != nil {
		die("0rtt echo: %v", err)
	}
	fmt.Printf("USED0RTT=%v ECHO_OK=%v\n", used, string(got) == msg)
	// require=false inverts the assertion: a server without early data
	// must reject 0-RTT cleanly — the handshake completes anyway and
	// the buffered stream bytes are delivered after it.
	if used != require || string(got) != msg {
		os.Exit(3)
	}
}

// runClientDgram dials with EnableDatagrams, sends MSG as an RFC 9221
// datagram, and verifies the echo datagram is byte-identical.
func runClientDgram(addr, msg string) {
	ctx, cancel := context.WithTimeout(context.Background(), 90*time.Second)
	defer cancel()
	conn, err := quic.DialAddr(ctx, addr, clientTLS(), clientQuic(true))
	if err != nil {
		die("dial: %v", err)
	}
	defer conn.CloseWithError(0, "done")
	if err := conn.SendDatagram([]byte(msg)); err != nil {
		die("send dgram: %v", err)
	}
	got, err := conn.ReceiveDatagram(ctx)
	if err != nil {
		die("recv dgram: %v", err)
	}
	fmt.Printf("DGRAM_OK=%v\n", string(got) == msg)
	if string(got) != msg {
		os.Exit(3)
	}
}

// dnsAnswer turns a wire-format DNS query into a minimal valid response:
// same ID/question, QR|RD|RA, one A answer pointing at 93.184.216.34.
func dnsAnswer(q []byte) []byte {
	if len(q) < 12 {
		return nil
	}
	i := 12
	for i < len(q) && q[i] != 0 {
		i += int(q[i]) + 1
	}
	i += 5 // root label + qtype + qclass
	if i > len(q) {
		return nil
	}
	resp := append([]byte{}, q[:i]...)
	resp[2], resp[3] = 0x81, 0x80
	binary.BigEndian.PutUint16(resp[6:8], 1)
	return append(resp,
		0xC0, 0x0C, // name: pointer to the question
		0x00, 0x01, // A
		0x00, 0x01, // IN
		0x00, 0x00, 0x00, 0x3C, // TTL 60
		0x00, 0x04, // rdlength
		93, 184, 216, 34, // 93.184.216.34
	)
}

// runH3Server serves a real HTTP/3 endpoint (quic-go's http3 package —
// QPACK, control streams, uni streams, the works) answering every GET's
// ?dns= parameter with a canned application/dns-message reply.
func runH3Server(addr string) {
	cert, err := tls.X509KeyPair([]byte(leafPEM), []byte(keyPEM))
	if err != nil {
		die("cert: %v", err)
	}
	mux := http.NewServeMux()
	mux.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
		q, _ := base64.RawURLEncoding.DecodeString(r.URL.Query().Get("dns"))
		resp := dnsAnswer(q)
		if resp == nil {
			w.WriteHeader(http.StatusBadRequest)
			return
		}
		w.Header().Set("Content-Type", "application/dns-message")
		_, _ = w.Write(resp)
	})
	uaddr, err := net.ResolveUDPAddr("udp", addr)
	if err != nil {
		die("resolve: %v", err)
	}
	pc, err := net.ListenUDP("udp", uaddr)
	if err != nil {
		die("listen: %v", err)
	}
	srv := &http3.Server{
		TLSConfig: &tls.Config{Certificates: []tls.Certificate{cert}},
		Handler:   mux,
	}
	fmt.Printf("READY %s\n", pc.LocalAddr().String())
	if err := srv.Serve(pc); err != nil {
		die("h3 serve: %v", err)
	}
}

func echoStream(st *quic.Stream) {
	_, _ = io.Copy(st, st)
	st.Close()
}

func runServer(addr string) {
	cert, err := tls.X509KeyPair([]byte(leafPEM), []byte(keyPEM))
	if err != nil {
		die("cert: %v", err)
	}
	tlsConf := &tls.Config{
		Certificates: []tls.Certificate{cert},
		NextProtos:   []string{"hq-29"},
	}
	ln, err := quic.ListenAddr(addr, tlsConf, &quic.Config{Allow0RTT: true})
	if err != nil {
		die("listen: %v", err)
	}
	defer ln.Close()
	fmt.Printf("READY %s\n", ln.Addr().String())
	ctx, cancel := context.WithTimeout(context.Background(), 60*time.Second)
	defer cancel()
	for {
		conn, err := ln.Accept(ctx)
		if err != nil {
			fmt.Println("SERVER_DONE")
			return
		}
		go func() {
			for {
				st, err := conn.AcceptStream(ctx)
				if err != nil {
					conn.CloseWithError(0, "done")
					return
				}
				go echoStream(st)
			}
		}()
	}
}

func main() {
	mode := flag.String("mode", "", "client|server|client0rtt|clientbadalpn|clientdgram|h3server")
	addr := flag.String("addr", "", "host:port")
	msg := flag.String("msg", "quicgo-ping", "payload to echo")
	require0RTT := flag.Bool("require0rtt", true, "client0rtt: require Used0RTT=true (false = expect clean rejection)")
	flag.Parse()
	if _, _, err := net.SplitHostPort(*addr); err != nil {
		die("bad addr %q: %v", *addr, err)
	}
	switch *mode {
	case "client":
		runClient(*addr, *msg)
	case "clientbadalpn":
		runClientBadALPN(*addr)
	case "clientdgram":
		runClientDgram(*addr, *msg)
	case "server":
		runServer(*addr)
	case "h3server":
		runH3Server(*addr)
	case "client0rtt":
		runClient0RTT(*addr, *msg, *require0RTT)
	default:
		die("unknown mode %q", *mode)
	}
}
