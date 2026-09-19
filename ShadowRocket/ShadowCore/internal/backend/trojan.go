package backend

import (
	"crypto/sha256"
	"crypto/tls"
	"encoding/hex"
	"fmt"
	"net"
	"sync"

	"shadowcore/internal/socks"
)

// Trojan backend. Request wire format (mirrors -[DLWTrojanBackend generateAuthData]):
//
//	hex(SHA224(password)) + CRLF + CMD + ATYP+addr+port + CRLF + payload
//
// CMD: 0x01 CONNECT, 0x03 UDP ASSOCIATE.
type trojanBackend struct {
	host, password string
	port           int
	skipVerify     bool
}

func (b *trojanBackend) Name() string { return "Trojan" }

func (b *trojanBackend) Dial(target string) (net.Conn, error) {
	addr, err := socks.EncodeAddr(target)
	if err != nil {
		return nil, err
	}
	d := &net.Dialer{}
	raw, err := tls.DialWithDialer(d, "tcp",
		net.JoinHostPort(b.host, fmt.Sprint(b.port)),
		&tls.Config{InsecureSkipVerify: b.skipVerify, ServerName: b.host})
	if err != nil {
		return nil, err
	}
	hdr := []byte(hex.EncodeToString(sha224Hex(b.password)))
	req := append(append(append(append(hdr, '\r', '\n', 0x01), addr...), '\r', '\n'), []byte{}...)
	if _, err := raw.Write(req); err != nil {
		raw.Close()
		return nil, err
	}
	return &trojanConn{Conn: raw}, nil
}

func sha224Hex(s string) []byte {
	sum := sha256.Sum224([]byte(s))
	return sum[:]
}

// trojanConn: writes are plain (header already sent); reads pass through.
type trojanConn struct {
	net.Conn
	wOnce sync.Once
}

func (c *trojanConn) Write(p []byte) (int, error) { return c.Conn.Write(p) }

func init() {
	Register("Trojan", func(s Server) (Backend, error) {
		return &trojanBackend{host: s.Host, port: s.Port, password: s.Password, skipVerify: true}, nil
	})
}
