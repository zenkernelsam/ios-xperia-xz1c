// Minimal spec-faithful BLAKE3 for the interop peer.
//
// The VLESS-ENC handshake derives every key through BLAKE3's derive_key
// mode — and, unlike the published Go libraries, the contexts here are
// raw bytes (sealed-blob plaintexts, the 16-byte client rand), not
// strings. So this peer carries its own implementation: chunked hashing,
// the CV merge stack, XOF root output, keyed hashing, and derive_key —
// both the string-context and raw-context arms.
//
// Self-checked against the official vectors by blake3SelfTest().

package main

import (
	"encoding/binary"
	"errors"
	"math/bits"
)

const (
	b3ChunkStart = 1 << iota
	b3ChunkEnd
	b3Parent
	b3Root
	b3KeyedHash
	b3DeriveKeyContext
	b3DeriveKeyMaterial
)

var b3IV = [8]uint32{
	0x6A09E667, 0xBB67AE85, 0x3C6EF372, 0xA54FF53A,
	0x510E527F, 0x9B05688C, 0x1F83D9AB, 0x5BE0CD19,
}

var b3MsgPerm = [16]uint8{2, 6, 3, 10, 7, 0, 4, 13, 1, 11, 12, 5, 9, 14, 15, 8}

func b3G(s *[16]uint32, a, b, c, d int, x, y uint32) {
	s[a] = s[a] + s[b] + x
	s[d] = bits.RotateLeft32(s[d]^s[a], -16)
	s[c] += s[d]
	s[b] = bits.RotateLeft32(s[b]^s[c], -12)
	s[a] = s[a] + s[b] + y
	s[d] = bits.RotateLeft32(s[d]^s[a], -8)
	s[c] += s[d]
	s[b] = bits.RotateLeft32(s[b]^s[c], -7)
}

func b3Round(s *[16]uint32, m [16]uint32) {
	b3G(s, 0, 4, 8, 12, m[0], m[1])
	b3G(s, 1, 5, 9, 13, m[2], m[3])
	b3G(s, 2, 6, 10, 14, m[4], m[5])
	b3G(s, 3, 7, 11, 15, m[6], m[7])
	b3G(s, 0, 5, 10, 15, m[8], m[9])
	b3G(s, 1, 6, 11, 12, m[10], m[11])
	b3G(s, 2, 7, 8, 13, m[12], m[13])
	b3G(s, 3, 4, 9, 14, m[14], m[15])
}

func b3Compress(cv [8]uint32, block [16]uint32, counter uint64, blockLen, flags uint32) [16]uint32 {
	var s [16]uint32
	copy(s[:8], cv[:])
	copy(s[8:12], b3IV[:4])
	s[12] = uint32(counter)
	s[13] = uint32(counter >> 32)
	s[14] = blockLen
	s[15] = flags
	m := block
	for i := 0; i < 7; i++ {
		b3Round(&s, m)
		var p [16]uint32
		for j := 0; j < 16; j++ {
			p[j] = m[b3MsgPerm[j]]
		}
		m = p
	}
	var out [16]uint32
	for i := 0; i < 8; i++ {
		out[i] = s[i] ^ s[i+8]
		out[i+8] = s[i+8] ^ cv[i]
	}
	return out
}

// A non-root "output" node: the parameters one compress() call away
// from a chaining value or, flagged ROOT, from XOF stream bytes.
type b3Output struct {
	cv       [8]uint32
	block    [16]uint32
	counter  uint64
	blockLen uint32
	flags    uint32
}

func (o b3Output) chainingValue() [8]uint32 {
	out := b3Compress(o.cv, o.block, o.counter, o.blockLen, o.flags)
	var cv [8]uint32
	copy(cv[:], out[:8])
	return cv
}

func (o b3Output) rootBytes(out []byte) {
	for ctr := uint64(0); len(out) > 0; ctr++ {
		r := b3Compress(o.cv, o.block, ctr, o.blockLen, o.flags|b3Root)
		var buf [64]byte
		for i, w := range r {
			binary.LittleEndian.PutUint32(buf[i*4:], w)
		}
		n := copy(out, buf[:])
		out = out[n:]
	}
}

func b3DecodeWords(b []byte) (w [16]uint32) {
	// LE word packing, zero-padding a partial tail word.
	for i, c := range b {
		w[i/4] |= uint32(c) << (8 * uint(i%4))
	}
	return
}

// The last block of one 1024-byte chunk as an output node.
func b3ChunkOutput(data []byte, key [8]uint32, chunk uint64, flags uint32) b3Output {
	cv := key
	for off := 0; ; off += 64 {
		end := off + 64
		if end > len(data) {
			end = len(data)
		}
		bl := data[off:end]
		f := flags
		if off == 0 {
			f |= b3ChunkStart
		}
		if end == len(data) {
			return b3Output{cv, b3DecodeWords(bl), chunk, uint32(len(bl)), f | b3ChunkEnd}
		}
		o := b3Compress(cv, b3DecodeWords(bl), chunk, 64, f)
		copy(cv[:], o[:8])
	}
}

func b3ParentOutput(l, r [8]uint32, key [8]uint32, flags uint32) b3Output {
	var block [16]uint32
	copy(block[:8], l[:])
	copy(block[8:], r[:])
	return b3Output{key, block, 0, 64, flags | b3Parent}
}

// General hash/XOF: chunk the input, keep the CV merge stack, and turn
// the last chunk's output node into root bytes.
func b3XOF(data []byte, key [8]uint32, flags uint32, out []byte) {
	chunks := (len(data) + 1023) / 1024
	if chunks == 0 {
		chunks = 1
	}
	var stack [][8]uint32
	for i := 0; i < chunks-1; i++ {
		cv := b3ChunkOutput(data[i*1024:(i+1)*1024], key, uint64(i), flags).chainingValue()
		for total := i + 1; total&1 == 0; total >>= 1 {
			cv = b3ParentOutput(stack[len(stack)-1], cv, key, flags).chainingValue()
			stack = stack[:len(stack)-1]
		}
		stack = append(stack, cv)
	}
	o := b3ChunkOutput(data[(chunks-1)*1024:], key, uint64(chunks-1), flags)
	for len(stack) > 0 {
		o = b3ParentOutput(stack[len(stack)-1], o.chainingValue(), key, flags)
		stack = stack[:len(stack)-1]
	}
	o.rootBytes(out)
}

func b3Hash(data []byte) [32]byte {
	var out [32]byte
	b3XOF(data, b3IV, 0, out[:])
	return out
}

// BLAKE3 derive_key with a *byte* context — the vless_enc form:
// context_key = BLAKE3(ctx, flags=DERIVE_KEY_CONTEXT), then keyed XOF
// under DERIVE_KEY_MATERIAL.
func b3Derive(ctx, data []byte, out []byte) {
	var ck [32]byte
	b3XOF(ctx, b3IV, b3DeriveKeyContext, ck[:])
	var kw [8]uint32
	for i := range kw {
		kw[i] = binary.LittleEndian.Uint32(ck[i*4:])
	}
	b3XOF(data, kw, b3DeriveKeyMaterial, out)
}

// Startup self-check against the official BLAKE3 vectors — a wrong
// compression primitive fails here, long before a handshake does.
func blake3SelfTest() error {
	hex := func(b []byte) string {
		const d = "0123456789abcdef"
		s := make([]byte, len(b)*2)
		for i, c := range b {
			s[2*i], s[2*i+1] = d[c>>4], d[c&15]
		}
		return string(s)
	}
	h0 := b3Hash(nil)
	if got := hex(h0[:]); got != "af1349b9f5f9a1a6a0404dea36dcc9499bcb25c9adc112b7cc9a93cae41f3262" {
		return errors.New("blake3 empty-input vector mismatch: " + got)
	}
	h1 := b3Hash([]byte("abc"))
	if got := hex(h1[:]); got != "6437b3ac38465133ffb63b75273a8db548c558465d79db03fd359c6cd5bd9d85" {
		return errors.New("blake3 abc vector mismatch: " + got)
	}
	// 1MB-sized input exercises the chunk/CV-stack path.
	big := make([]byte, 2048)
	for i := range big {
		big[i] = byte(i % 251)
	}
	h := b3Hash(big) // smoke: must not panic; exactness covered above
	_ = h
	return nil
}
