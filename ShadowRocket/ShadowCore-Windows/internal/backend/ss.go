package backend

import (
	"crypto/aes"
	"crypto/cipher"
	"crypto/hmac"
	"crypto/md5"
	"crypto/rand"
	"crypto/sha1"
	"encoding/binary"
	"fmt"
	"io"
	"net"
	"sync"

	"shadowcore/internal/socks"
)

// Shadowsocks AEAD (aes-128-gcm / aes-256-gcm) — stdlib only.
// Mirrors the DLWSSBackend wire format: [salt][enc(len)+tag][enc(payload)+tag].
type ssBackend struct {
	host, password, method string
	port                   int
	keyLen                 int
}

func (b *ssBackend) Name() string { return "Shadowsocks" }

func (b *ssBackend) Dial(target string) (net.Conn, error) {
	addr, err := socks.EncodeAddr(target)
	if err != nil {
		return nil, err
	}
	raw, err := net.Dial("tcp", net.JoinHostPort(b.host, fmt.Sprint(b.port)))
	if err != nil {
		return nil, err
	}
	c := &ssConn{Conn: raw, master: evpBytesToKey(b.password, b.keyLen), keyLen: b.keyLen}
	if _, err := c.Write(addr); err != nil { // first write carries the header
		raw.Close()
		return nil, err
	}
	return c, nil
}

func init() {
	Register("Shadowsocks", func(s Server) (Backend, error) { return newSS(s) })
	Register("SS", func(s Server) (Backend, error) { return newSS(s) })
}

func newSS(s Server) (Backend, error) {
	kl := 0
	switch s.Method {
	case "aes-128-gcm":
		kl = 16
	case "aes-256-gcm", "":
		kl = 32
	default:
		return nil, fmt.Errorf("SS method %q unsupported (use aes-128-gcm/aes-256-gcm)", s.Method)
	}
	return &ssBackend{host: s.Host, port: s.Port, password: s.Password, method: s.Method, keyLen: kl}, nil
}

// ---- crypto helpers ----

// evpBytesToKey = OpenSSL EVP_BytesToKey(MD5, salt=nil, 1 iter).
func evpBytesToKey(password string, n int) []byte {
	var out, prev []byte
	for len(out) < n {
		h := md5.New()
		h.Write(prev)
		h.Write([]byte(password))
		prev = h.Sum(nil)
		out = append(out, prev...)
	}
	return out[:n]
}

// hkdfSHA1 implements HKDF(Extract+Expand) with SHA-1, matching SS subkey derivation.
func hkdfSHA1(secret, salt []byte, info string, n int) []byte {
	if salt == nil {
		salt = make([]byte, sha1.Size)
	}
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

func incNonce(n *[12]byte) {
	for i := 0; i < 12; i++ {
		n[i]++
		if n[i] != 0 {
			return
		}
	}
}

// ---- streaming AEAD conn ----

type ssConn struct {
	net.Conn
	master []byte
	keyLen int

	wOnce   sync.Once
	wErr    error
	wSub    []byte
	wAEAD   cipher.AEAD
	wNonce  [12]byte

	rSub   []byte
	rAEAD  cipher.AEAD
	rNonce [12]byte
	rBuf   []byte
	rMu    sync.Mutex
}

func newAEAD(k []byte) (cipher.AEAD, error) {
	blk, err := aes.NewCipher(k)
	if err != nil {
		return nil, err
	}
	return cipher.NewGCM(blk)
}

func (c *ssConn) Write(p []byte) (int, error) {
	c.wOnce.Do(func() {
		salt := make([]byte, c.keyLen)
		if _, e := rand.Read(salt); e != nil {
			c.wErr = e
			return
		}
		c.wSub = hkdfSHA1(c.master, salt, "ss-subkey", c.keyLen)
		c.wAEAD, c.wErr = newAEAD(c.wSub)
		if c.wErr == nil {
			_, c.wErr = c.Conn.Write(salt)
		}
	})
	if c.wErr != nil {
		return 0, c.wErr
	}
	lenBE := []byte{byte(len(p) >> 8), byte(len(p))}
	out := make([]byte, 0, 2+16+len(p)+16)
	out = c.wAEAD.Seal(out, c.wNonce[:], lenBE, nil)
	incNonce(&c.wNonce)
	out = c.wAEAD.Seal(out, c.wNonce[:], p, nil)
	incNonce(&c.wNonce)
	if _, err := c.Conn.Write(out); err != nil {
		return 0, err
	}
	return len(p), nil
}

func (c *ssConn) Read(p []byte) (int, error) {
	c.rMu.Lock()
	defer c.rMu.Unlock()
	if len(c.rBuf) == 0 {
		if c.rAEAD == nil {
			salt := make([]byte, c.keyLen)
			if _, err := io.ReadFull(c.Conn, salt); err != nil {
				return 0, err
			}
			c.rSub = hkdfSHA1(c.master, salt, "ss-subkey", c.keyLen)
			aead, err := newAEAD(c.rSub)
			if err != nil {
				return 0, err
			}
			c.rAEAD = aead
		}
		lenBuf := make([]byte, 2+16)
		if _, err := io.ReadFull(c.Conn, lenBuf); err != nil {
			return 0, err
		}
		if _, err := c.rAEAD.Open(lenBuf[:0], c.rNonce[:], lenBuf, nil); err != nil {
			return 0, err
		}
		incNonce(&c.rNonce)
		n := int(binary.BigEndian.Uint16(lenBuf[:2]))
		pay := make([]byte, n+16)
		if _, err := io.ReadFull(c.Conn, pay); err != nil {
			return 0, err
		}
		plain, err := c.rAEAD.Open(pay[:0], c.rNonce[:], pay, nil)
		if err != nil {
			return 0, err
		}
		incNonce(&c.rNonce)
		c.rBuf = plain
	}
	n := copy(p, c.rBuf)
	c.rBuf = c.rBuf[n:]
	return n, nil
}
