// Command snell-peer prints the fixed vectors a Rust implementation of Snell's record layer is pinned
// against, computed from the *published* primitives rather than from this project's code.
//
// Nothing here imports an implementation of Snell: the key comes from Go's own Argon2id
// (`golang.org/x/crypto/argon2`, the reference implementation), the record header and body come from
// Go's `crypto/cipher` GCM, and the request comes from the byte layout written down in
// `sing-snell`'s `request.go`. That is the same shape as `scripts/mmdb-peer` and `scripts/mkcp-peer`:
// two implementations, one batch of bytes, and the disagreement is the finding.
//
//	cd core/scripts/snell-peer && go run .
//
// The parameters are the ones Surge's own client uses (`DeriveKey` in `sing-snell/crypto.go`:
// Argon2id with opslimit 3, memlimit 8 KiB, one lane, and the first sixteen bytes of a thirty-two
// byte output).
package main

import (
	"crypto/aes"
	"crypto/cipher"
	"encoding/hex"
	"fmt"
	"golang.org/x/crypto/argon2"
)

// The passphrase and salt both ends of the vector agree on. The salt is a fixed sixteen bytes rather
// than a random one so the vector can be a constant; in a connection it is drawn per connection and
// travels in front of the first record.
const psk = "shadowcore-interop"

var salt = []byte{
	0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
	0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
}

// The record whose seal is printed: `04 00 00 | pad 0000 | len 0004`, the seven-byte plaintext header
// of a record carrying four bytes (the field order is `sing-snell`'s `sealHeader`).
var headerPlain = []byte{0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04}

// And its four payload bytes, which are also the request's first four bytes so one vector covers the
// layout both ways round.
var payload = []byte{0x01, 0x01, 0x00, 0x01}

// The request this project's encoder has to produce for a name and a port.
const requestHost = "example.com"
const requestPort = 443

func main() {
	key := argon2.IDKey([]byte(psk), salt, 3, 8, 1, 32)[:16]
	fmt.Printf("psk=%s\n", psk)
	fmt.Printf("salt=%s\n", hex.EncodeToString(salt))
	fmt.Printf("key=%s\n", hex.EncodeToString(key))

	block, err := aes.NewCipher(key)
	if err != nil {
		panic(err)
	}
	aead, err := cipher.NewGCM(block)
	if err != nil {
		panic(err)
	}

	// A header is sealed with the nonce the record starts at, and a body with the next one: the
	// counter advances once per AEAD operation, not once per record.
	nonce := make([]byte, 12)
	header := aead.Seal(nil, nonce, headerPlain, nil)
	increaseNonce(nonce)
	body := aead.Seal(nil, nonce, payload, nil)
	fmt.Printf("header=%s\n", hex.EncodeToString(header))
	fmt.Printf("body=%s\n", hex.EncodeToString(body))

	// `01 01 00 | hostlen | host | port_be16` - request version, CommandConnect, no client id.
	request := []byte{0x01, 0x01, 0x00, byte(len(requestHost))}
	request = append(request, requestHost...)
	request = append(request, byte(requestPort>>8), byte(requestPort&0xff))
	fmt.Printf("request=%s\n", hex.EncodeToString(request))
}

// increaseNonce is `sing-snell`'s `IncreaseNonce`: byte-wise, least significant first, which is the
// same thing as a little-endian counter that carries.
func increaseNonce(nonce []byte) {
	for index := range nonce {
		nonce[index]++
		if nonce[index] != 0 {
			return
		}
	}
}
