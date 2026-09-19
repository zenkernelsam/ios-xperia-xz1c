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
	"encoding/hex"
	"fmt"
)

type vector struct {
	name                 string
	key, nonce, aad, pt  []byte
	omitBody             bool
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
	emit(vector{"AES-256-GCM", seq(32, 0x00), seq(12, 0x00), aad, pt, false})
	// Non-zero nonce, empty aad, single byte: not symmetric with the above.
	emit(vector{"AES-256-GCM/1-byte/no-aad", seq(32, 0x20), seq(12, 0x0b), nil, []byte{0x42}, false})
	// The size the SS hot path actually carries.
	emit(vector{"AES-256-GCM/1500/no-aad", seq(32, 0x40), seq(12, 0x80), nil, ramp(1500), true})
}
