// VLESS Encryption (mlkem768x25519plus) interop peer — the server side.
//
// An independent implementation of the wire contract the Rust core
// ports from PacketTunnel: the client flight ([rand16][per-key masked
// material][one-shot sealed records][pad]), the server flight (MAX_NONCE
// blob seal + ticket + padlen records), and the post-handshake record
// layer ([17 03 03][len][aead], headers CTR-masked in random mode).
// Everything the Rust side seals must open here and vice versa — a
// divergent BLAKE3/KDF/nonce rule fails the tag check immediately.
//
// Usage: interop-peer vless-enc <port> <auth> <aead>
//   auth = native|xorpub|random   aead = aes|chacha
// Prints `ENC_SPEC=mlkem768x25519plus.<auth>.1rtt.<ek>.<xpub>` so the
// caller can hand the client its public spec, then READY and listens.
// Each connection: server flight, then echo every decrypted record.

package main

import (
	"crypto/aes"
	"crypto/cipher"
	"crypto/ecdh"
	"crypto/mlkem"
	"crypto/rand"
	"encoding/base64"
	"encoding/binary"
	"fmt"
	"io"
	"net"
	"os"
	"sync"
	"time"

	"golang.org/x/crypto/chacha20poly1305"
)

// --- record-layer AEAD: BLAKE3-derive 32B key, 12B BE-bumped nonce ----

var encMaxNonce = [12]byte{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}

type encAead struct {
	a     cipher.AEAD
	nonce [12]byte
}

func newEncAead(ctx, keyData []byte, aesHW bool) *encAead {
	var key [32]byte
	b3Derive(ctx, keyData, key[:])
	var a cipher.AEAD
	var err error
	if aesHW {
		var b cipher.Block
		b, err = aes.NewCipher(key[:])
		if err == nil {
			a, err = cipher.NewGCM(b)
		}
	} else {
		a, err = chacha20poly1305.New(key[:])
	}
	if err != nil {
		panic(err)
	}
	return &encAead{a: a}
}

func (e *encAead) bump() {
	for i := 11; i >= 0; i-- {
		e.nonce[i]++
		if e.nonce[i] != 0 {
			break
		}
	}
}

func (e *encAead) seal(aad, pt []byte) []byte {
	e.bump() // the binary bumps before use — first record is nonce 1
	return e.a.Seal(nil, e.nonce[:], pt, aad)
}

func (e *encAead) sealWith(nonce *[12]byte, aad, pt []byte) []byte {
	return e.a.Seal(nil, nonce[:], pt, aad)
}

func (e *encAead) open(aad, ct []byte) ([]byte, error) {
	e.bump()
	return e.a.Open(nil, e.nonce[:], ct, aad)
}

// --- CTR mask: AES-256-CTR keyed derive_key("VLESS", seed), iv = 16B --

func encCtrMask(seed, iv, buf []byte) {
	var key [32]byte
	b3Derive([]byte("VLESS"), seed, key[:])
	b, _ := aes.NewCipher(key[:])
	var ivb [16]byte
	copy(ivb[:], iv)
	cipher.NewCTR(b, ivb[:]).XORKeyStream(buf, buf)
}

// --- server side ----------------------------------------------------

func serveVlessEnc(port, auth, aeadName string) error {
	if err := blake3SelfTest(); err != nil {
		return err
	}
	aesHW := aeadName == "aes"

	// Server statics: one mlkem768 ek + one x25519 pub in the spec.
	dk, err := mlkem.GenerateKey768()
	if err != nil {
		return err
	}
	xk, err := ecdh.X25519().GenerateKey(rand.Reader)
	if err != nil {
		return err
	}
	b64 := base64.RawURLEncoding.EncodeToString
	fmt.Printf("ENC_SPEC=mlkem768x25519plus.%s.1rtt.%s.%s\n",
		auth, b64(dk.EncapsulationKey().Bytes()), b64(xk.PublicKey().Bytes()))
	fmt.Println("READY")
	os.Stdout.Sync()

	ln, err := net.Listen("tcp", ":"+port)
	if err != nil {
		return err
	}
	// Server-side ticket cache: the 16B wire ticket → the 64 bytes of
	// resumable keymat secrets (keymat[..64]) it maps to.
	var tickets sync.Map
	for {
		c, err := ln.Accept()
		if err != nil {
			return err
		}
		go vlessEncConn(c, auth, aesHW, dk, xk, &tickets)
	}
}

// readFull with a deadline — a stalled peer should fail, not hang.
func encReadFull(c net.Conn, buf []byte) error {
	c.SetReadDeadline(time.Now().Add(15 * time.Second))
	_, err := io.ReadFull(c, buf)
	return err
}

// Fill exactly one more chunk, then hand off to the flight parser. The
// flight is self-delimiting through its sealed length record.
func vlessEncConn(c net.Conn, auth string, aesHW bool, dk *mlkem.DecapsulationKey768, xk *ecdh.PrivateKey, tickets *sync.Map) {
	defer c.Close()
	if err := vlessEncServe(c, auth, aesHW, dk, xk, tickets); err != nil {
		fmt.Fprintf(os.Stderr, "[vless-enc] conn: %v\n", err)
	}
}

// A fresh wire ticket: BE16 TTL ‖ 14 random bytes.
func encNewTicket() [16]byte {
	var t [16]byte
	binary.BigEndian.PutUint16(t[:2], 3600)
	rand.Read(t[2:])
	return t
}

func vlessEncServe(c net.Conn, auth string, aesHW bool, dk *mlkem.DecapsulationKey768, xk *ecdh.PrivateKey, tickets *sync.Map) error {
	masked := auth != "native"

	// ---- client flight: [rand16][per-key material][sealed records][pad]
	head := make([]byte, 16)
	if err := encReadFull(c, head); err != nil {
		return err
	}
	seed := head

	// Per-key material: mlkem ct 1088 then x25519 pub 32, each with the
	// spec-blob CTR mask (non-native) plus the chained prev-ss mask over
	// the first 32 bytes of keys after the first.
	var lastSS, prev [32]byte
	var ekBytes = dk.EncapsulationKey().Bytes()
	keySeeds := [][]byte{ekBytes, xk.PublicKey().Bytes()}
	for i, specBlob := range keySeeds {
		mlen := 32
		if i == 0 {
			mlen = 1088
		}
		material := make([]byte, mlen)
		if err := encReadFull(c, material); err != nil {
			return err
		}
		if masked {
			encCtrMask(specBlob, seed, material)
		}
		if i > 0 {
			encCtrMask(prev[:], seed, material[:32])
		}
		if i == 0 {
			ss, err := dk.Decapsulate(material)
			if err != nil {
				return fmt.Errorf("mlkem decaps: %w", err)
			}
			copy(lastSS[:], ss)
		} else {
			pub, err := ecdh.X25519().NewPublicKey(material)
			if err != nil {
				return fmt.Errorf("x25519 pub: %w", err)
			}
			ss, err := xk.ECDH(pub)
			if err != nil {
				return fmt.Errorf("x25519: %w", err)
			}
			copy(lastSS[:], ss)
		}
		prev = lastSS
		if i < len(keySeeds)-1 {
			chain := make([]byte, 32)
			if err := encReadFull(c, chain); err != nil {
				return err
			}
		}
	}

	// Sealed records under the one-shot aead (ctx=seed, data=lastSS).
	one := newEncAead(seed, lastSS[:], aesHW)
	lpt, err := one.open(nil, readN(c, 18))
	if err != nil {
		return fmt.Errorf("flight len seal: %w", err)
	}
	blobLen := int(binary.BigEndian.Uint16(lpt[:2]))

	var keymat [96]byte
	var sw, sr *encAead
	var wire []byte
	var wiv, riv [16]byte // record-layer CTR ivs (random mode)

	if blobLen == 32 {
		// ---- 0-RTT resumed flight: [len32 seal][ticket16->32B seal]
		ticketCT := readN(c, 32)
		tpt, err := one.open(nil, ticketCT)
		if err != nil {
			return fmt.Errorf("ticket seal: %w", err)
		}
		if len(tpt) != 16 {
			return fmt.Errorf("ticket pt %d != 16", len(tpt))
		}
		var t16 [16]byte
		copy(t16[:], tpt)
		v, ok := tickets.Load(t16)
		if !ok {
			return fmt.Errorf("unknown resumption ticket")
		}
		cached := v.([64]byte)
		copy(keymat[:64], cached[:])
		copy(keymat[64:], lastSS[:])
		// Server read ctx = the 32-byte sealed ticket record, verbatim.
		sr = newEncAead(ticketCT[:32], keymat[:], aesHW)
		// Reply: 16B plaintext seed, then the raw-seal tail + records
		// keyed on ctx = that seed.
		var srvSeed [16]byte
		rand.Read(srvSeed[:])
		sw = newEncAead(srvSeed[:], keymat[:], aesHW)
		wire = append(wire, srvSeed[:]...)
		nt := encNewTicket()
		var sec [64]byte
		copy(sec[:], keymat[:64])
		tickets.Store(nt, sec)
		wire = append(wire, sw.seal(nil, nt[:])...)
		wire = append(wire, sw.seal(nil, []byte{0, 0})...)
		copy(wiv[:], srvSeed[:])
		copy(riv[:], seed)
	} else {
		// ---- 1-RTT flight: [len][blob][padlen][pad]
		clientBlob, err := one.open(nil, readN(c, blobLen))
		if err != nil {
			return fmt.Errorf("flight blob seal: %w", err)
		}
		if len(clientBlob) != 1216 {
			return fmt.Errorf("client blob %d != 1216", len(clientBlob))
		}
		padPt, err := one.open(nil, readN(c, 18))
		if err != nil {
			return fmt.Errorf("flight padlen seal: %w", err)
		}
		if n := int(binary.BigEndian.Uint16(padPt[:2])); n > 0 {
			if err := encReadFull(c, make([]byte, n)); err != nil {
				return err
			}
		}

		// Server flight: encaps to the client's sealed ek + fresh x25519.
		ek, err := mlkem.NewEncapsulationKey768(clientBlob[:1184])
		if err != nil {
			return fmt.Errorf("client ek: %w", err)
		}
		mlkemSS, ct := ek.Encapsulate()
		x2, err := ecdh.X25519().GenerateKey(rand.Reader)
		if err != nil {
			return err
		}
		cliX, err := ecdh.X25519().NewPublicKey(clientBlob[1184:])
		if err != nil {
			return fmt.Errorf("client xpub: %w", err)
		}
		xSS, err := x2.ECDH(cliX)
		if err != nil {
			return fmt.Errorf("x25519 reply: %w", err)
		}
		sblob := append(append([]byte{}, ct...), x2.PublicKey().Bytes()...)

		copy(keymat[0:32], mlkemSS)
		copy(keymat[32:64], xSS)
		copy(keymat[64:], lastSS[:])

		w1 := newEncAead(seed, lastSS[:], aesHW)
		wire = w1.sealWith(&encMaxNonce, nil, sblob)
		sw = newEncAead(sblob, keymat[:], aesHW)
		sr = newEncAead(clientBlob, keymat[:], aesHW)
		nt := encNewTicket()
		var sec [64]byte
		copy(sec[:], keymat[:64])
		tickets.Store(nt, sec)
		wire = append(wire, sw.seal(nil, nt[:])...)
		wire = append(wire, sw.seal(nil, []byte{0, 0})...)
		copy(wiv[:], sblob[:16])
		copy(riv[:], seed)
	}
	if _, err := c.Write(wire); err != nil {
		return err
	}

	// ---- record layer: read [hdr5][ct], echo pt back as records.
	var writeStream, readStream cipher.Stream
	if auth == "random" {
		var k [32]byte
		b3Derive([]byte("VLESS"), keymat[:], k[:])
		wb, _ := aes.NewCipher(k[:])
		rb, _ := aes.NewCipher(k[:])
		writeStream = cipher.NewCTR(wb, wiv[:])
		readStream = cipher.NewCTR(rb, riv[:])
	}
	buf := make([]byte, 17000)
	for {
		var hdr [5]byte
		if err := encReadFull(c, hdr[:]); err != nil {
			return err
		}
		if readStream != nil {
			readStream.XORKeyStream(hdr[:], hdr[:])
		}
		if hdr[0] != 23 && hdr[0] != 22 && hdr[0] != 21 && hdr[0] != 20 {
			return fmt.Errorf("bad record type %d", hdr[0])
		}
		n := int(binary.BigEndian.Uint16(hdr[3:5]))
		if n > len(buf) {
			return fmt.Errorf("record %d too big", n)
		}
		body := buf[:n]
		if err := encReadFull(c, body); err != nil {
			return err
		}
		pt, err := sr.open(hdr[:], body)
		if err != nil {
			return fmt.Errorf("record open: %w", err)
		}
		// Echo: record frame = hdr(pt+16) ‖ sealed.
		var eh [5]byte
		eh[0], eh[1], eh[2] = 23, 3, 3
		binary.BigEndian.PutUint16(eh[3:5], uint16(len(pt)+16))
		out := append([]byte{}, eh[:]...)
		out = append(out, sw.seal(eh[:], pt)...)
		if writeStream != nil {
			writeStream.XORKeyStream(out[:5], out[:5])
		}
		if _, err := c.Write(out); err != nil {
			return err
		}
	}
}

// readN pulls exactly n bytes into a fresh slice.
func readN(c net.Conn, n int) []byte {
	b := make([]byte, n)
	if err := encReadFull(c, b); err != nil {
		panic(err)
	}
	return b
}
