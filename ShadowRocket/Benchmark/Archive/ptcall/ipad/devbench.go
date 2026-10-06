// shadowbench-dev: 在 iPad(越狱) 上跑的设备基准探针.
//
// 两个用途:
//  1. 验证整条交付链路: Go(darwin/arm64) -> vtool 改平台号 -> 重签名 -> deb -> dpkg -i -> 执行.
//     它只要能跑起来, 就说明"引擎进 deb 上真机测"这条路是通的.
//  2. 顺手给出目标机的硬件基线: 同机 Go 标准库 AES-256-GCM 的吞吐/CPU-s-per-GiB,
//     用来和 VM 里那台(1348 MB/s)以及原版引擎(248 MB/s)对照.
//
// 口径与 Benchmark/Archive/ptcall/pttool 对 齐: 16 KiB 记录、空 AAD、5 轮取中位、
// 同时报 ns/record + MiB/s + MB/s + CPU-s/GiB (在越狱机上 MB/s 会漂, CPU-s 才是稳的那个).
//
// 这里为什么两个单位都报: pttool 那边(原版 appex) 用的是十进制 MB/s, 而这个工具一直用 MiB/s。
// 同一台机器上两者差 4.9%, 不写清楚就会把 1285.7 MiB/s 直接当成 1285.7 MB/s 去和原版的
// 352.6 MB/s 对比, 得出 3.65× 而真值是 3.82×。
package main

import (
	"crypto/aes"
	"crypto/cipher"
	"fmt"
	"os"
	"runtime"
	"sort"
	"strconv"
	"strings"
	"syscall"
	"time"
)

// 两个单位都报的原因见文件头注释(原版那边用十进制 MB/s, 这里一直是 MiB/s)。
func fmtBoth(mib float64) string {
	return fmt.Sprintf("%8.1f MiB/s = %8.1f MB/s", mib, mib*1048576/1e6)
}

const (
	recordSize = 16384
	iters      = 20000
	runs       = 5
)

func sysctlStr(name string) string {
	v, err := syscall.Sysctl(name)
	if err != nil {
		return "-"
	}
	return v
}

// syscall 包里只有 Sysctl(string) 与 SysctlUint32；hw.optional.arm.FEAT_AES 这类是 64 位量，
// 所以直接读字符串再自己解析，比按 32 位读安全。
func sysctlInt(name string) int64 {
	s, err := syscall.Sysctl(name)
	if err != nil {
		return -1
	}
	v, err := strconv.ParseInt(strings.TrimRight(s, "\x00"), 10, 64)
	if err != nil {
		return -1
	}
	return v
}

func cpuSeconds() float64 {
	var ru syscall.Rusage
	if err := syscall.Getrusage(syscall.RUSAGE_SELF, &ru); err != nil {
		return 0
	}
	return float64(ru.Utime.Sec) + float64(ru.Utime.Usec)/1e6 +
		float64(ru.Stime.Sec) + float64(ru.Stime.Usec)/1e6
}

func main() {
	fmt.Printf("shadowbench-dev on %s/%s, go %s\n", runtime.GOOS, runtime.GOARCH, runtime.Version())
	fmt.Printf("  model        %s\n", sysctlStr("hw.model"))
	fmt.Printf("  product      %s %s\n", sysctlStr("hw.machine"), sysctlStr("kern.osversion"))
	fmt.Printf("  ncpu         %d\n", sysctlInt("hw.ncpu"))
	fmt.Printf("  pagesize     %d\n", os.Getpagesize())
	fmt.Printf("  cpufreq      %d Hz\n", sysctlInt("hw.cpufrequency"))
	fmt.Printf("  FEAT_AES     %d   FEAT_PMULL %d\n",
		sysctlInt("hw.optional.arm.FEAT_AES"), sysctlInt("hw.optional.arm.FEAT_PMULL"))

	key := make([]byte, 32)
	nonce := make([]byte, 12)
	buf := make([]byte, recordSize)
	for i := range key {
		key[i] = byte(i)
	}
	for i := range buf {
		buf[i] = byte(i * 7)
	}
	block, err := aes.NewCipher(key)
	if err != nil {
		fmt.Fprintf(os.Stderr, "aes init: %v\n", err)
		os.Exit(2)
	}
	aead, err := cipher.NewGCM(block)
	if err != nil {
		fmt.Fprintf(os.Stderr, "gcm init: %v\n", err)
		os.Exit(2)
	}
	dst := make([]byte, 0, recordSize+aead.Overhead())

	// 同一口径复刻 pttool: 每记录重建一次 AEAD(等价于原版每条记录都重做 beforenm),
	// 以及复用 AEAD 两种口径都报, 免得日后拿错数字比.
	perRecord := func() (float64, float64, float64) {
		ns := make([]float64, 0, runs)
		cpu := make([]float64, 0, runs)
		for r := 0; r < runs; r++ {
			for i := 0; i < 200; i++ {
				b, _ := aes.NewCipher(key)
				a, _ := cipher.NewGCM(b)
				dst = a.Seal(dst[:0], nonce, buf, nil)
			}
			c0 := cpuSeconds()
			t0 := time.Now()
			for i := 0; i < iters; i++ {
				b, _ := aes.NewCipher(key)
				a, _ := cipher.NewGCM(b)
				dst = a.Seal(dst[:0], nonce, buf, nil)
				if len(dst) != recordSize+16 {
					fmt.Fprintln(os.Stderr, "unexpected seal length")
					os.Exit(3)
				}
			}
			el := time.Since(t0).Seconds()
			ns = append(ns, el/float64(iters)*1e9)
			cpu = append(cpu, (cpuSeconds()-c0)/(float64(recordSize)*iters)*1073741824.0)
		}
		sort.Float64s(ns)
		sort.Float64s(cpu)
		med := ns[runs/2]
		return med, float64(recordSize) / (med / 1e9) / 1048576.0, cpu[runs/2]
	}

	medNS, mib, cpuPerGiB := perRecord()
	fmt.Printf("aes-256-gcm 16 KiB, per-record key schedule, median of %d\n", runs)
	fmt.Printf("  %9.0f ns/record   %s   %.2f CPU-s/GiB\n", medNS, fmtBoth(mib), cpuPerGiB)

	// 复用 AEAD 的口径(密钥调度只做一次), 便于和 ring/RustCrypto 的 "reuse" 行并列.
	ns := make([]float64, 0, runs)
	for r := 0; r < runs; r++ {
		for i := 0; i < 200; i++ {
			dst = aead.Seal(dst[:0], nonce, buf, nil)
		}
		t0 := time.Now()
		for i := 0; i < iters; i++ {
			dst = aead.Seal(dst[:0], nonce, buf, nil)
		}
		ns = append(ns, time.Since(t0).Seconds()/float64(iters)*1e9)
	}
	sort.Float64s(ns)
	fmt.Printf("  %9.0f ns/record   %s   (reuse)\n",
		ns[runs/2], fmtBoth(float64(recordSize)/(ns[runs/2]/1e9)/1048576.0))
}
