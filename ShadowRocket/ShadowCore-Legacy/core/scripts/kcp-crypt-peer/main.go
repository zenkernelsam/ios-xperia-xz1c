// The KCP block-crypt vectors, printed by the peer's own library.
//
// The engine's `DLWKcpBlockCrypt` is kcp-go's crypt plus kcptun's frame around it, and
// `-[DLWKcpBlockCrypt initWithPassword:keySize:]` says which derivation: `CCKeyDerivationPBKDF` with
// the salt "kcp-go", SHA-1, 4096 rounds and a 32 byte output - kcptun's own
//
//	pass := pbkdf2.Key([]byte(config.Key), []byte("kcp-go"), 4096, 32, sha1.New)
//
// `kcp-go`'s `NewAESBlockCrypt` is the cipher itself: CFB with a fixed `initialVector`, re-seeded on
// every call, so a packet's frame depends on nothing before it. This prints the derived key, the raw
// crypt output and the frame a packet goes on the wire as:
//
//	| crc32(plaintext) BE (4B) | crypt(plaintext) |
//
// which is what the engine's `update:length:` reads back (`crc32` at the frame's head, compared before
// the ciphertext is trusted).
//
// Run it with `go run .`.
package main

import (
	"crypto/sha1"
	"crypto/sha256"
	"encoding/binary"
	"encoding/hex"
	"fmt"
	"hash/crc32"

	kcp "github.com/xtaci/kcp-go/v5"
	"golang.org/x/crypto/pbkdf2"
)

func show(label string, bytes []byte) {
	fmt.Printf("%s %s\n", label, hex.EncodeToString(bytes))
}

func main() {
	const password = "it's a secrect"
	key := pbkdf2.Key([]byte(password), []byte("kcp-go"), 4096, 32, sha1.New)
	show("key", key)

	// AES-128 out of the 32 derived bytes, which is what a frame of keySize 16 uses.
	crypt, err := kcp.NewAESBlockCrypt(key[:16])
	if err != nil {
		panic(err)
	}

	payloads := [][]byte{
		[]byte("the first packet"),
		[]byte("second"),
		// Not a multiple of the block: the tail rule is what this one pins.
		[]byte("a packet whose length is not a multiple of sixteen"),
	}
	for at, payload := range payloads {
		sealed := make([]byte, len(payload))
		crypt.Encrypt(sealed, payload)
		show(fmt.Sprintf("crypt%d", at), sealed)

		frame := make([]byte, 4+len(sealed))
		binary.BigEndian.PutUint32(frame, crc32.ChecksumIEEE(payload))
		copy(frame[4:], sealed)
		show(fmt.Sprintf("frame%d", at), frame)

		// And back again, which is the direction the engine does on a received datagram.
		opened := make([]byte, len(sealed))
		crypt.Decrypt(opened, sealed)
		show(fmt.Sprintf("opened%d", at), opened)
	}

	// The AEAD sibling, which is what a node's `seed` builds: `-[DLWMkcpCrypt initWithSeed:]` derives 32
	// bytes (a SHA-256 context - its init writes the SHA-256 IV and its digest size is 32), takes the
	// first 16 as the key, and asks for a 12 byte nonce.
	//
	// The frame this prints is `[nonce][ciphertext+tag]`, and it is the peer's own shape rather than this
	// program's: `Seal` refuses a `dst` that is nil or that has no room left after its length, so the
	// caller writes the nonce into a buffer and leaves the capacity for the seal.
	digest := sha256.Sum256([]byte("a seed"))
	gcm, err := kcp.NewAESGCMCrypt(digest[:16])
	if err != nil {
		panic(err)
	}
	sealer, ok := gcm.(interface {
		Seal(dst, nonce, plaintext, additionalData []byte) []byte
		NonceSize() int
		Overhead() int
	})
	if !ok {
		panic("the AEAD crypt does not seal")
	}
	fmt.Println("gcm nonce", sealer.NonceSize(), "overhead", sealer.Overhead(), "key", hex.EncodeToString(digest[:16]))
	nonce := make([]byte, sealer.NonceSize())
	for at, payload := range payloads {
		// The nonce travels with the packet, so the peer reads it back off the wire instead of deriving
		// it - which is why any rule that never repeats is allowed.
		nonce[len(nonce)-1] = byte(at)
		frame := make([]byte, len(nonce), len(nonce)+len(payload)+sealer.Overhead())
		copy(frame, nonce)
		show(fmt.Sprintf("gcm%d", at), sealer.Seal(frame, nonce, payload, nil))
	}
}
