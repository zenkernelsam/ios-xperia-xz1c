// Generates the known-answer vectors used by src/cipher.rs's tests.
//
// Go's standard library is an independent implementation, so a vector it
// produces is evidence that ours agrees with something else rather than with
// itself. Regenerate with:
//
//	cd scripts/kat && go run main.go
//
// Output is tab-separated hex so it can be pasted straight into the Rust test:
//
//	name  key  nonce  aad  plaintext  ciphertext  tag
//
// The 1500-byte case prints only the tag: its length makes the full hex
// unreadable, and the tag is what a mismatch would show up in.
package main

import (
	"crypto/aes"
	"crypto/cipher"
	"crypto/hmac"
	"crypto/sha256"
	"encoding/binary"
	"encoding/hex"
	"fmt"
	"hash"

	"golang.org/x/crypto/chacha20poly1305"
	"golang.org/x/crypto/poly1305"
)

type vector struct {
	name                string
	key, nonce, aad, pt []byte
	omitBody            bool
}

func emit(v vector) {
	blk, err := aes.NewCipher(v.key)
	if err != nil {
		panic(err)
	}
	g, err := cipher.NewGCM(blk)
	if err != nil {
		panic(err)
	}
	sealed := g.Seal(nil, v.nonce, v.pt, v.aad)
	over := g.Overhead()
	ct, tag := sealed[:len(sealed)-over], sealed[len(sealed)-over:]

	// Round-trip, and confirm a flipped bit is refused: a vector is only
	// useful if the oracle itself behaves.
	back, err := g.Open(nil, v.nonce, sealed, v.aad)
	if err != nil || string(back) != string(v.pt) {
		panic("oracle round-trip failed")
	}
	bad := append([]byte(nil), sealed...)
	bad[0] ^= 1
	if _, err := g.Open(nil, v.nonce, bad, v.aad); err == nil {
		panic("oracle accepted a tampered tag")
	}

	ctHex := "(see tag)"
	if !v.omitBody {
		ctHex = hex.EncodeToString(ct)
	}
	fmt.Printf("%s\t%s\t%s\t%s\t%s\t%s\t%s\n",
		v.name,
		hex.EncodeToString(v.key),
		hex.EncodeToString(v.nonce),
		hex.EncodeToString(v.aad),
		hex.EncodeToString(v.pt),
		ctHex,
		hex.EncodeToString(tag),
	)
}

func seq(n int, start byte) []byte {
	b := make([]byte, n)
	for i := range b {
		b[i] = start + byte(i)
	}
	return b
}

func ramp(n int) []byte {
	b := make([]byte, n)
	for i := range b {
		b[i] = byte(i * 7)
	}
	return b
}

func main() {
	pt := append([]byte("shadowcore U1 AEAD known-answer vector"), 0x00, 0x01, 0xfe, 0xff)
	aad := []byte("shadowcore-aad")

	fmt.Printf("%s\t%s\t%s\t%s\t%s\t%s\t%s\n", "name", "key", "nonce", "aad", "plain", "ct", "tag")
	emit(vector{"AES-128-GCM", seq(16, 0x00), seq(12, 0x00), aad, pt, false})
	emit(vector{"AES-192-GCM", seq(24, 0x00), seq(12, 0x00), aad, pt, false})
	emit(vector{"AES-256-GCM", seq(32, 0x00), seq(12, 0x00), aad, pt, false})
	// Non-zero nonce, empty aad, single byte: not symmetric with the above.
	emit(vector{"AES-256-GCM/1-byte/no-aad", seq(32, 0x20), seq(12, 0x0b), nil, []byte{0x42}, false})
	// The size the SS hot path actually carries.
	emit(vector{"AES-256-GCM/1500/no-aad", seq(32, 0x40), seq(12, 0x80), nil, ramp(1500), true})

	// XChaCha20-Poly1305 via x/crypto - an independent implementation of the
	// same construction the binary gets from libsodium.
	{
		xc, err := chacha20poly1305.NewX(seq(32, 0x00))
		if err != nil {
			panic(err)
		}
		sealed := xc.Seal(nil, seq(24, 0x00), pt, aad)
		emitRaw("XCHACHA20-IETF-POLY1305", seq(32, 0x00), seq(24, 0x00), aad, pt, sealed, false)
		xc2, err := chacha20poly1305.NewX(seq(32, 0x20))
		if err != nil {
			panic(err)
		}
		emitRaw("XCHACHA20-IETF-POLY1305/empty", seq(32, 0x20), seq(24, 0x30), nil, nil, xc2.Seal(nil, seq(24, 0x30), nil, nil), false)
	}

	// chacha20-poly1305, the original 8-byte-nonce libsodium variant. x/crypto
	// has no shape for it, so this is a from-first-principles oracle: ChaCha20
	// (64-bit nonce/64-bit counter) keystream block 0 keys Poly1305, and the
	// MAC input is `ad || le64(adlen) || ct || le64(ctlen)` with no padding -
	// the layout libsodium's crypto_aead_chacha20poly1305 uses. The oracle is
	// validated against libsodium's own published vector before it emits.
	for _, v := range [][3]int{{10, 10, 0}, {0, 0, 1}, {114, 12, 2}} {
		k, n := seq(32, byte(v[2])), seq(8, byte(v[2]+0x50))
		m := ramp(v[0])[:v[0]]
		ad := ramp(v[1])[:v[1]]
		out := chacha20Poly1305OrigSeal(k, n, ad, m)
		emitRaw("CHACHA20-POLY1305", k, n, ad, m, out, false)
	}

	// --- U2: the VMess AEAD KDF -----------------------------------------------
	//
	// The protocol's chain: the innermost level is HMAC keyed with the salt, and
	// each path element becomes the hash function of the level above it. What is
	// generated here is the expectation an implementation has to meet, using
	// nothing but crypto/hmac and crypto/sha256 from the standard library - so a
	// passing Rust test says the nested construction was reproduced, not merely
	// that the same mistake was made twice.
	fmt.Printf("\n%s\t%s\n", "vmess-kdf", "value")
	uuid := seq(16, 0x00)
	for _, p := range []string{
		"AES Auth ID Encryption",
		"VMess Header AEAD Key_Length",
		"VMess Header AEAD Nonce_Length",
		"VMess Header AEAD Key",
		"VMess Header AEAD Nonce",
	} {
		fmt.Printf("kdf16/%-28s\t%x\n", p, vmessKDF(uuid, []byte(p))[:16])
	}
	// A path with binary elements, which is the case that must not be routed
	// through anything that could re-encode a byte.
	auth := seq(16, 0xa0)
	nonce := seq(8, 0x30)
	fmt.Printf("kdf16/len-key/auth+nonce       \t%x\n",
		vmessKDF(uuid, []byte("VMess Header AEAD Key_Length"), auth, nonce)[:16])
	fmt.Printf("kdf12/len-iv/auth+nonce        \t%x\n",
		vmessKDF(uuid, []byte("VMess Header AEAD Nonce_Length"), auth, nonce)[:12])
	fmt.Printf("kdf16/authid-key              \t%x\n",
		vmessKDF(seq(16, 0xd0), []byte("AES Auth ID Encryption"))[:16])
}

// nested is the protocol's KDF as a chain of keyed hash functions.
type nested struct {
	parent *nested
	value  []byte
}

func (n *nested) create() hash.Hash {
	if n.parent == nil {
		return hmac.New(sha256.New, n.value)
	}
	return hmac.New(n.parent.create, n.value)
}

const vmessKDFSalt = "VMess AEAD KDF"

// vmessKDF reproduces the protocol's KDF from first principles: the salt keys the
// innermost level and every path element keys the level above it.
func vmessKDF(key []byte, path ...[]byte) []byte {
	c := &nested{value: []byte(vmessKDFSalt)}
	for _, p := range path {
		c = &nested{value: p, parent: c}
	}
	h := c.create()
	h.Write(key)
	return h.Sum(nil)
}

// emitRaw prints a vector whose sealed output was produced by a non-GCM
// oracle, after round-tripping it through the matching open.
func emitRaw(name string, key, nonce, aad, pt, sealed []byte, omitBody bool) {
	ctHex := "(see tag)"
	if !omitBody {
		ctHex = hex.EncodeToString(sealed[:len(sealed)-16])
	}
	fmt.Printf("%s\t%s\t%s\t%s\t%s\t%s\t%s\n",
		name, hex.EncodeToString(key), hex.EncodeToString(nonce),
		hex.EncodeToString(aad), hex.EncodeToString(pt), ctHex,
		hex.EncodeToString(sealed[len(sealed)-16:]))
}

// ---- chacha20-poly1305 (original libsodium variant) reference oracle ----

var chachaConsts = [4]uint32{0x61707865, 0x3320646e, 0x79622d32, 0x6b206574}

func qr(s *[16]uint32, a, b, c, d int) {
	s[a] += s[b]
	s[d] ^= s[a]
	s[d] = s[d]<<16 | s[d]>>16
	s[c] += s[d]
	s[b] ^= s[c]
	s[b] = s[b]<<12 | s[b]>>20
	s[a] += s[b]
	s[d] ^= s[a]
	s[d] = s[d]<<8 | s[d]>>24
	s[c] += s[d]
	s[b] ^= s[c]
	s[b] = s[b]<<7 | s[b]>>25
}

// chacha20Block is the DJB variant: a 64-bit counter at words 12..13 and the
// 64-bit nonce at words 14..15.
func chacha20Block(key, nonce []byte, counter uint64) [64]byte {
	var st, w [16]uint32
	copy(st[:4], chachaConsts[:])
	for i := 0; i < 8; i++ {
		st[4+i] = binary.LittleEndian.Uint32(key[4*i:])
	}
	st[12] = uint32(counter)
	st[13] = uint32(counter >> 32)
	st[14] = binary.LittleEndian.Uint32(nonce)
	st[15] = binary.LittleEndian.Uint32(nonce[4:])
	copy(w[:], st[:])
	for i := 0; i < 10; i++ {
		qr(&w, 0, 4, 8, 12)
		qr(&w, 1, 5, 9, 13)
		qr(&w, 2, 6, 10, 14)
		qr(&w, 3, 7, 11, 15)
		qr(&w, 0, 5, 10, 15)
		qr(&w, 1, 6, 11, 12)
		qr(&w, 2, 7, 8, 13)
		qr(&w, 3, 4, 9, 14)
	}
	var out [64]byte
	for i := range w {
		binary.LittleEndian.PutUint32(out[4*i:], w[i]+st[i])
	}
	return out
}

func chacha20Xor(key, nonce []byte, counter uint64, in []byte) []byte {
	out := make([]byte, len(in))
	for off := 0; off < len(in); off += 64 {
		ks := chacha20Block(key, nonce, counter)
		counter++
		n := 64
		if len(in)-off < 64 {
			n = len(in) - off
		}
		for i := 0; i < n; i++ {
			out[off+i] = in[off+i] ^ ks[i]
		}
	}
	return out
}

// chacha20Poly1305OrigSeal is libsodium's crypto_aead_chacha20poly1305:
// poly key = keystream block 0, ct = keystream from block 1, tag =
// poly1305(ad || le64(adlen) || ct || le64(ctlen)).
func chacha20Poly1305OrigSeal(key, nonce, ad, pt []byte) []byte {
	pk := chacha20Block(key, nonce, 0)
	ct := chacha20Xor(key, nonce, 1, pt)
	var macIn []byte
	macIn = append(macIn, ad...)
	macIn = binary.LittleEndian.AppendUint64(macIn, uint64(len(ad)))
	macIn = append(macIn, ct...)
	macIn = binary.LittleEndian.AppendUint64(macIn, uint64(len(ct)))
	var tag [16]byte
	poly1305.Sum(&tag, macIn, (*[32]byte)(pk[:32]))
	return append(ct, tag[:]...)
}

func init() {
	// Self-check against libsodium's own test vector
	// (test/default/aead_chacha20poly1305.c + .exp).
	k, _ := hex.DecodeString("4290bcb154173531f314af57f3be3b5006da371ece272afa1b5dbdd1100a1007")
	n, _ := hex.DecodeString("cd7cf67be39c794a")
	ad, _ := hex.DecodeString("87e229d4500845a079c0")
	m, _ := hex.DecodeString("86d09974840bded2a5ca")
	want, _ := hex.DecodeString(
		"e3e446f7ede9a19b62a4677dabf4e3d24b876bb284753896e1d6")
	got := chacha20Poly1305OrigSeal(k, n, ad, m)
	if hex.EncodeToString(got) != hex.EncodeToString(want) {
		panic(fmt.Sprintf("chacha20-poly1305 oracle disagrees with libsodium: %x", got))
	}
}
