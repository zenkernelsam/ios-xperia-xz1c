// An independent kcptun peer — what `plugin=kcptun` talks to on the wire.
//
// PacketTunnel's DLWKcpSession is a port of xtaci's kcp-go + smux stack, so
// the faithful independent counterpart is exactly that stack as a server:
// `kcp.ListenWithOptions` (crypt + FEC + IKCP) feeding `smux.Server`
// (SYN/PSH/FIN streams), each accepted stream echoed back byte-for-byte.
//
// Behaviour a test can assert:
//   - accepts one kcp client, opens smux at the configured version
//   - echoes every PSH payload back on the same stream
//   - a FIN'd stream gets closed after its rx is flushed
//
// Flags: -kcptun enables it; the port arg is the UDP listen address.
package main

import (
	"crypto/pbkdf2"
	"crypto/sha1"
	"fmt"
	"io"
	"net"
	"os"
	"time"

	"github.com/golang/snappy"
	kcp "github.com/xtaci/kcp-go/v5"
	smux "github.com/xtaci/smux"
)

type kcpPeerCfg struct {
	crypt   string
	key     string
	mode    string
	mtu     int
	sndwnd  int
	rcvwnd  int
	dshard  int
	pshard  int
	nocomp  bool
	smuxver int
}

func defaultKcpPeerCfg() kcpPeerCfg {
	return kcpPeerCfg{
		crypt: "aes", key: "it's a secrect", mode: "fast",
		mtu: 1350, sndwnd: 1024, rcvwnd: 1024,
		dshard: 10, pshard: 3, nocomp: true, smuxver: 1,
	}
}

// The kcptun convention: callers PBKDF2 the passphrase themselves
// (kcp-go's NewXxxBlockCrypt takes the derived bytes verbatim). `xor` gets
// the raw passphrase — NewSimpleXORBlockCrypt derives its table internally
// with a different salt/round count than PacketTunnel's table, so for the
// binary's dialect the xor variant is driven through an explicit crypt too.
func kcpBlock(name, key string) (kcp.BlockCrypt, error) {
	dk, _ := pbkdf2.Key(sha1.New, key, []byte("kcp-go"), 4096, 32)
	switch name {
	case "aes", "aes-256":
		return kcp.NewAESBlockCrypt(dk[:32])
	case "aes-128":
		return kcp.NewAESBlockCrypt(dk[:16])
	case "aes-192":
		return kcp.NewAESBlockCrypt(dk[:24])
	case "aes-128gcm":
		return kcp.NewAESGCMCrypt(dk[:16])
	case "aes-192gcm":
		return kcp.NewAESGCMCrypt(dk[:24])
	case "aes-256gcm", "aes-gcm":
		return kcp.NewAESGCMCrypt(dk[:32])
	case "salsa20":
		return kcp.NewSalsa20BlockCrypt(dk[:32])
	case "twofish":
		return kcp.NewTwofishBlockCrypt(dk[:32])
	case "3des":
		return kcp.NewTripleDESBlockCrypt(dk[:24])
	case "blowfish":
		return kcp.NewBlowfishBlockCrypt(dk[:32])
	case "cast5":
		return kcp.NewCast5BlockCrypt(dk[:16])
	case "xtea":
		return kcp.NewXTEABlockCrypt(dk[:16])
	case "tea":
		return kcp.NewTEABlockCrypt(dk[:16])
	case "xor":
		// DLWKcpXorBlockCrypt: PBKDF2-HMAC-SHA1 over the PBKDF2-derived key,
		// salt `sH3CIVoF#rWLtJo6`, 32 rounds, 2048-byte table.
		tbl, _ := pbkdf2.Key(sha1.New, string(dk[:32]), []byte(`sH3CIVoF#rWLtJo6`), 32, 2048)
		return &xorCrypt{tbl: tbl}, nil
	case "none":
		return kcp.NewNoneBlockCrypt(dk[:32])
	}
	return nil, fmt.Errorf("unknown kcp crypt %q", name)
}

// xorCrypt is PacketTunnel's `DLWKcpXorBlockCrypt` — a 2048-byte PBKDF2 table
// (salt `sH3CIVoF#rWLtJo6`, 32 rounds) rolling over the whole datagram.
type xorCrypt struct{ tbl []byte }

func (x *xorCrypt) Encrypt(dst, src []byte) {
	for i := range src {
		dst[i] = src[i] ^ x.tbl[i%len(x.tbl)]
	}
}
func (x *xorCrypt) Decrypt(dst, src []byte) { x.Encrypt(dst, src) }

func serveKcptun(port string, c kcpPeerCfg) error {
	// kcp-go keys CFB ciphers by the raw passphrase (PBKDF2 happens inside
	// NewXxxBlockCrypt), which is exactly what the binary's `key=` feeds.
	block, err := kcpBlock(c.crypt, c.key)
	if err != nil {
		return err
	}
	l, err := kcp.ListenWithOptions(":"+port, block, c.dshard, c.pshard)
	if err != nil {
		return err
	}
	defer l.Close()
	fmt.Fprintf(os.Stderr, "kcptun peer on :%s crypt=%s mode=%s fec=%d/%d smuxv%d nocomp=%v\n",
		port, c.crypt, c.mode, c.dshard, c.pshard, c.smuxver, c.nocomp)
	for {
		conn, err := l.AcceptKCP()
		if err != nil {
			return err
		}
		fmt.Fprintf(os.Stderr, "peer: accepted conn from %v\n", conn.RemoteAddr())
		go handleKcpConn(conn, c)
	}
}

func handleKcpConn(conn *kcp.UDPSession, c kcpPeerCfg) {
	defer conn.Close()
	modes := map[string][4]int{
		"normal": {0, 40, 2, 1},
		"fast":   {0, 30, 2, 1},
		"fast2":  {1, 20, 2, 1},
		"fast3":  {1, 10, 2, 1},
	}
	m := modes[c.mode]
	conn.SetNoDelay(m[0], m[1], m[2], m[3])
	conn.SetWindowSize(c.sndwnd, c.rcvwnd)
	conn.SetMtu(c.mtu)
	cfg := smux.DefaultConfig()
	cfg.Version = c.smuxver
	// kcptun `!nocomp`: smux sits on a snappy-framed stream over the kcp conn.
	var base io.ReadWriteCloser = conn
	if !c.nocomp {
		base = newCompStream(conn)
	}
	mux, err := smux.Server(base, cfg)
	if err != nil {
		return
	}
	defer mux.Close()
	for {
		stream, err := mux.AcceptStream()
		if err != nil {
			fmt.Fprintf(os.Stderr, "peer: accept stream err: %v\n", err)
			return
		}
		fmt.Fprintf(os.Stderr, "peer: opened stream %d\n", stream.ID())
		go echoSmuxStream(stream)
	}
}

// compStream is kcptun's `newCompStream` — the snappy framed codec between
// the kcp conn and smux when `nocomp=false`.
type compStream struct {
	net.Conn
	r *snappy.Reader
	w *snappy.Writer
}

func newCompStream(conn net.Conn) *compStream {
	return &compStream{conn, snappy.NewReader(conn), snappy.NewBufferedWriter(conn)}
}

func (c *compStream) Read(p []byte) (int, error) { return c.r.Read(p) }
func (c *compStream) Write(p []byte) (int, error) {
	n, err := c.w.Write(p)
	if err == nil {
		err = c.w.Flush()
	}
	return n, err
}

func echoSmuxStream(s *smux.Stream) {
	defer s.Close()
	var total int
	defer func() { fmt.Fprintf(os.Stderr, "peer: stream %d done, %d bytes\n", s.ID(), total) }()
	// Echo with a read deadline so an idle stream does not wedge the peer.
	buf := make([]byte, 32*1024)
	for {
		_ = s.SetReadDeadline(time.Now().Add(120 * time.Second))
		n, err := s.Read(buf)
		total += n
		if n > 0 {
			if _, werr := s.Write(buf[:n]); werr != nil {
				return
			}
		}
		if err != nil {
			return // EOF or deadline — the peer side is done with this stream
		}
	}
}
