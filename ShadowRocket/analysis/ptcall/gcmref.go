// gcmref.go -- Go 标准库 AES-256-GCM 参考实现.
//
// 两个用途:
//   1) 字节级对拍: 输出 ct/tag, 与 pttool 调原版派发器/上游 libsodium 的结果逐字节比较.
//   2) 同机硬件参考列: Go 的 crypto/aes + ghash 在 arm64 上走硬件指令, 用来判断
//      原版路径是否真的吃到硬件加速 (配合 openssl speed -evp aes-256-gcm 交叉验证).
//
// 用法:
//   go run gcmref.go                       # 默认向量 (handover §8 的参考轮值)
//   go run gcmref.go -bench 20000 -size 16384
//   go run gcmref.go -bench 20000 -size 16384 -runs 5
//   go run gcmref.go -key <hex> -nonce <hex> -pt <hex>
package main

import (
	"crypto/aes"
	"crypto/cipher"
	"encoding/hex"
	"flag"
	"fmt"
	"os"
	"sort"
	"time"
)

const (
	defKey   = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f"
	defNonce = "a0a1a2a3a4a5a6a7a8a9aaab"
	defPt    = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f" +
		"202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f"
)

func mustHex(name, s string) []byte {
	b, err := hex.DecodeString(s)
	if err != nil {
		fmt.Fprintf(os.Stderr, "bad %s: %v\n", name, err)
		os.Exit(2)
	}
	return b
}

func newGCM(key []byte) (cipher.AEAD, error) {
	block, err := aes.NewCipher(key)
	if err != nil {
		return nil, err
	}
	return cipher.NewGCM(block)
}

func main() {
	keyHex := flag.String("key", defKey, "AES-256 key (hex)")
	nonceHex := flag.String("nonce", defNonce, "nonce (hex)")
	ptHex := flag.String("pt", defPt, "plaintext (hex)")
	bench := flag.Int("bench", 0, "benchmark iterations (0 = single vector)")
	size := flag.Int("size", 16384, "record size in bytes for -bench")
	runs := flag.Int("runs", 1, "benchmark repeats")
	rebuild := flag.Bool("rebuild", false, "re-create the AEAD per record (key schedule per record)")
	flag.Parse()

	key := mustHex("key", *keyHex)
	nonce := mustHex("nonce", *nonceHex)
	pt := mustHex("pt", *ptHex)

	aead, err := newGCM(key)
	if err != nil {
		fmt.Fprintf(os.Stderr, "gcm init: %v\n", err)
		os.Exit(2)
	}

	if *bench == 0 {
		out := aead.Seal(nil, nonce, pt, nil)
		n := len(pt)
		fmt.Printf("key      = %s\n", *keyHex)
		fmt.Printf("nonce    = %s\n", *nonceHex)
		fmt.Printf("ptlen    = %d\n", n)
		fmt.Printf("ct       = %s\n", hex.EncodeToString(out[:n]))
		fmt.Printf("tag      = %s\n", hex.EncodeToString(out[n:]))
		fmt.Printf("ct||tag  = %s\n", hex.EncodeToString(out))
		return
	}

	// bench: 口径与 pttool 对齐 -- 每条记录一次 Seal, 不重建 cipher 时等价于"密钥调度只做一次";
	// -rebuild 则每条记录重建(对齐原版派发器里 crypto_aead_aes256gcm_encrypt 每条
	// 记录都做一次 beforenm 的行为).
	buf := make([]byte, *size)
	for i := range buf {
		buf[i] = byte(i)
	}
	dst := make([]byte, 0, *size+aead.Overhead())
	var ns []float64
	var mbps []float64
	for r := 0; r < *runs; r++ {
		local := aead
		if *rebuild {
			local, _ = newGCM(key)
		}
		for i := 0; i < 200; i++ { // warm-up
			dst = local.Seal(dst[:0], nonce, buf, nil)
		}
		start := time.Now()
		for i := 0; i < *bench; i++ {
			dst = local.Seal(dst[:0], nonce, buf, nil)
		}
		el := time.Since(start).Seconds()
		total := float64(*size) * float64(*bench)
		ns = append(ns, el/float64(*bench)*1e9)
		mbps = append(mbps, total/el/1e6)
		fmt.Printf("run %d: %8.0f ns/record  %8.1f MB/s\n", r+1, ns[r], mbps[r])
	}
	median := func(v []float64) float64 {
		s := append([]float64(nil), v...)
		sort.Float64s(s)
		return s[len(s)/2]
	}
	fmt.Printf("median: %8.0f ns/record  %8.1f MB/s  (size=%d, iters=%d, runs=%d, rebuild=%v)\n",
		median(ns), median(mbps), *size, *bench, *runs, *rebuild)
}
