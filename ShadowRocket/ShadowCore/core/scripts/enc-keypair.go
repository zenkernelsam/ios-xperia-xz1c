// Generates the key pair a VLESS-Encryption interop run needs, in the two sizes the two ends want.
//
// A node's `decryption` and a client's `encryption` are deliberately not the same bytes: Xray's
// inbound takes the *decapsulation* half of an ML-KEM-768 pair, which FIPS 203 expresses as a
// 64-byte seed, and the client takes the 1184-byte encapsulation key derived from it. An X25519
// node is the same idea the other way round (32 bytes of private key there, the public key here).
//
// Both values are printed as unpadded base64url, one per line, because that is what the config
// string carries. Standard library only, so it needs no module download.
package main

import (
	"crypto/ecdh"
	"crypto/mlkem"
	"crypto/rand"
	"encoding/base64"
	"fmt"
)

func main() {
	seed := make([]byte, 64)
	if _, err := rand.Read(seed); err != nil {
		panic(err)
	}
	dk, err := mlkem.NewDecapsulationKey768(seed)
	if err != nil {
		panic(err)
	}
	fmt.Printf("seed=%s\n", base64.RawURLEncoding.EncodeToString(seed))
	fmt.Printf("pub=%s\n", base64.RawURLEncoding.EncodeToString(dk.EncapsulationKey().Bytes()))

	private, err := ecdh.X25519().GenerateKey(rand.Reader)
	if err != nil {
		panic(err)
	}
	fmt.Printf("x25519_seed=%s\n", base64.RawURLEncoding.EncodeToString(private.Bytes()))
	fmt.Printf("x25519_pub=%s\n", base64.RawURLEncoding.EncodeToString(private.PublicKey().Bytes()))
}
