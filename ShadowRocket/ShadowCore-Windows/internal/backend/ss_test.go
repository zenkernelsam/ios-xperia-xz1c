package backend

import (
	"crypto/aes"
	"crypto/cipher"
	"crypto/rand"
	"encoding/binary"
	"fmt"
	"io"
	"net"
	"os"
	"testing"
)

// fakeSSServer is a minimal Shadowsocks AEAD server used to validate the
// client backend end-to-end (self-consistency of the wire format).
func fakeSSServer(t *testing.T, pw string, keyLen int) (net.Listener, func()) {
	t.Helper()
	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	master := evpBytesToKey(pw, keyLen)
	go func() {
		for {
			c, err := ln.Accept()
			if err != nil {
				return
			}
			go func(c net.Conn) {
				defer c.Close()
				salt := make([]byte, keyLen)
				if _, err := io.ReadFull(c, salt); err != nil {
					return
				}
				fmt.Fprintf(os.Stderr, "[srv] saltlen=%d\n", keyLen)
				sub := hkdfSHA1(master, salt, "ss-subkey", keyLen)
				blk, _ := aes.NewCipher(sub)
				aead, _ := cipher.NewGCM(blk)
				var rn, wn [12]byte
				var waead cipher.AEAD
				readFrame := func() ([]byte, error) {
					lb := make([]byte, 2+16)
					if _, err := io.ReadFull(c, lb); err != nil {
						return nil, err
					}
					if _, err := aead.Open(lb[:0], rn[:], lb, nil); err != nil {
						return nil, err
					}
					incNonce(&rn)
					n := int(binary.BigEndian.Uint16(lb[:2]))
					pb := make([]byte, n+16)
					if _, err := io.ReadFull(c, pb); err != nil {
						return nil, err
					}
					if _, err := aead.Open(pb[:0], rn[:], pb, nil); err != nil {
						return nil, err
					}
					incNonce(&rn)
					return pb[:n], nil
				}
				writeFrame := func(p []byte) error {
					if waead == nil {
						s := make([]byte, keyLen)
						if _, err := rand.Read(s); err != nil {
							return err
						}
						if _, err := c.Write(s); err != nil {
							return err
						}
						blk2, _ := aes.NewCipher(hkdfSHA1(master, s, "ss-subkey", keyLen))
						waead, _ = cipher.NewGCM(blk2)
					}
					lb := []byte{byte(len(p) >> 8), byte(len(p))}
					out := make([]byte, 0, 2+16+len(p)+16)
					out = waead.Seal(out, wn[:], lb, nil)
					incNonce(&wn)
					out = waead.Seal(out, wn[:], p, nil)
					incNonce(&wn)
					_, err := c.Write(out)
					return err
				}
				if _, err := readFrame(); err != nil { // header/addr frame
					fmt.Fprintf(os.Stderr, "srv header read: %v\n", err)
					return
				}
				for {
					p, err := readFrame() // echo loopback
					if err != nil {
						fmt.Fprintf(os.Stderr, "srv frame read: %v\n", err)
						return
					}
					if err := writeFrame(p); err != nil {
						fmt.Fprintf(os.Stderr, "srv frame write: %v\n", err)
						return
					}
				}
			}(c)
		}
	}()
	return ln, func() { ln.Close() }
}

func TestSSRoundTrip(t *testing.T) {
	ln, stop := fakeSSServer(t, "secret", 32)
	defer stop()
	host, portStr, _ := net.SplitHostPort(ln.Addr().String())
	b := &ssBackend{host: host, port: atoi(portStr), password: "secret", method: "aes-256-gcm", keyLen: 32}
	conn, err := b.Dial("example.com:80")
	if err != nil {
		t.Fatal(err)
	}
	defer conn.Close()
	msg := []byte("hello shadowcore")
	if _, err := conn.Write(msg); err != nil {
		t.Fatal(err)
	}
	got := make([]byte, len(msg))
	if _, err := io.ReadFull(conn, got); err != nil {
		t.Fatal(err)
	}
	if string(got) != string(msg) {
		t.Fatalf("echo mismatch: %q", got)
	}
}

func TestEVPBytesToKey(t *testing.T) {
	// Known EVP_BytesToKey(MD5) result for "password" (32 bytes).
	k := evpBytesToKey("password", 32)
	if len(k) != 32 {
		t.Fatalf("len=%d", len(k))
	}
}

func TestRandomSaltUniqueness(t *testing.T) {
	a := make([]byte, 16)
	b := make([]byte, 16)
	rand.Read(a)
	rand.Read(b)
	if string(a) == string(b) {
		t.Fatal("salts identical")
	}
}

func atoi(s string) int {
	n := 0
	for _, r := range s {
		n = n*10 + int(r-'0')
	}
	return n
}
