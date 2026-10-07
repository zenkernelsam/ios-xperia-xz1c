// sbench: 设备端自足的 SOCKS 跑分器.
//
// 为什么不用 ShadowCore/scripts/bench.sh: 它依赖 python3(origin)、sing-box(SS 服务端)、
// curl(客户端)、ps(CPU 采样). 越狱 iPad 上这些不一定齐, 而且"逐行换成设备上的等价物"本身
// 就是新变量. 所以这里把四件事都做进同一个纯 Go 二进制:
//
//	origin(内存 blob HTTP 服务) + Shadowsocks 服务端(SIP004 AEAD) + SOCKS5 客户端 + 计量
//
// 口径与 bench.sh 对齐的地方: 同一个 SS 密码/加密套件; 客户端走 SOCKS5 全量 GET 一个
// blob; 吞吐 = 一轮内所有连接的总字节 / 最慢连接的墙钟; TTFB 只在单连接时report;
// CPU-s/GB 按 SIZE_MB*conns 归一; RUNS 轮取中位.
//
// 与 bench.sh 有意不同的一点: origin 用内存 blob(不落盘, 不用 python), 所以 direct 基线
// 会偏高; 但所有 contestant 都是同一条基线, 排序与相对关系不受影响.
//
// 子命令:
//
//	sbench serve --origin-port P --ss-port Q [--size-mb N] [--cipher C] [--password W]
//	sbench run   --engine-bin PATH [--engine-name N] [--engine-config sc|sb|xr|FILE]
//	             [--conns "1 8"] [--runs 5] [--size-mb 64] [--engine-arg -config]
//
// SS 线格式按 shadowcore-go(internal/backend/ss.go, 即原版 DLWSSBackend 的格式)实现:
//
//	master = EVP_BytesToKey(MD5, salt=nil, 1 iter)  -> subkey = HKDF-SHA1(master, salt, "ss-subkey")
//	上行 [salt][AEAD(len BE16)][AEAD(payload)]..., 非逐字节自增 nonce; 首段 payload 是目标地址.
package main

import (
	"bufio"
	"context"
	"crypto/aes"
	"crypto/cipher"
	"crypto/hmac"
	"crypto/md5"
	"crypto/rand"
	"crypto/sha1"
	"crypto/sha256"
	"encoding/binary"
	"encoding/hex"
	"encoding/json"
	"flag"
	"fmt"
	"io"
	"net"
	"net/http"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"sort"
	"strconv"
	"strings"
	"syscall"
	"time"

	"golang.org/x/crypto/chacha20poly1305"
)

// ---------------- SS: SIP004 AEAD ----------------

func evpBytesToKey(password string, n int) []byte {
	var out, prev []byte
	for len(out) < n {
		h := md5.New()
		h.Write(prev)
		h.Write([]byte(password))
		prev = h.Sum(nil)
		out = append(out, prev...)
	}
	return out[:n]
}

func hkdfSHA1(secret, salt []byte, info string, n int) []byte {
	if salt == nil {
		salt = make([]byte, sha1.Size)
	}
	prk := hmac.New(sha1.New, salt)
	prk.Write(secret)
	key := prk.Sum(nil)
	var out, t []byte
	for i := byte(1); len(out) < n; i++ {
		m := hmac.New(sha1.New, key)
		m.Write(t)
		m.Write([]byte(info))
		m.Write([]byte{i})
		t = m.Sum(nil)
		out = append(out, t...)
	}
	return out[:n]
}

func incNonce(n *[12]byte) {
	for i := 0; i < 12; i++ {
		n[i]++
		if n[i] != 0 {
			return
		}
	}
}

func newAEAD(k []byte) (cipher.AEAD, error) {
	blk, err := aes.NewCipher(k)
	if err != nil {
		return nil, err
	}
	return cipher.NewGCM(blk)
}

// newAEADFor 按 cipher 名造 AEAD。SIP004 的帧格式与子密钥派生对两种 cipher 是一样的
// (salt 长度 = 密钥长度, subkey = HKDF-SHA1(master, salt, "ss-subkey")), 只有 AEAD 本体不同:
// aes-*-gcm 用 AES-GCM, chacha20-ietf-poly1305 用 ChaCha20-Poly1305。
// 加它是因为 bench.sh 本来就有 CIPHER 开关, 而"原版 AES-GCM 单块串行"这个发现正好需要
// 两套 cipher 并列才看得出是算法还是实现问题。
func newAEADFor(cipherName string, k []byte) (cipher.AEAD, error) {
	switch cipherName {
	case "aes-128-gcm", "aes-256-gcm", "":
		return newAEAD(k)
	case "chacha20-ietf-poly1305", "chacha20-poly1305":
		return chacha20poly1305.New(k)
	}
	return nil, fmt.Errorf("unsupported cipher %q", cipherName)
}

var keyLenFor = map[string]int{
	"aes-128-gcm":            16,
	"aes-256-gcm":            32,
	"chacha20-ietf-poly1305": 32,
	"chacha20-poly1305":      32,
}

// ssReader 解密一条 SS 上行流(客户端 -> 服务端方向).
type ssReader struct {
	c      net.Conn
	aead   cipher.AEAD
	nonce  [12]byte
	buf    []byte
	opened bool
}

func newSSReader(c net.Conn, password string, keyLen int, cipherName string) (*ssReader, error) {
	salt := make([]byte, keyLen)
	if _, err := io.ReadFull(c, salt); err != nil {
		return nil, err
	}
	aead, err := newAEADFor(cipherName, hkdfSHA1(evpBytesToKey(password, keyLen), salt, "ss-subkey", keyLen))
	if err != nil {
		return nil, err
	}
	return &ssReader{c: c, aead: aead}, nil
}

func (r *ssReader) Read(p []byte) (int, error) {
	if len(r.buf) == 0 {
		lenBuf := make([]byte, 2+16)
		if _, err := io.ReadFull(r.c, lenBuf); err != nil {
			return 0, err
		}
		if _, err := r.aead.Open(lenBuf[:0], r.nonce[:], lenBuf, nil); err != nil {
			return 0, fmt.Errorf("ss: bad length tag: %w", err)
		}
		incNonce(&r.nonce)
		n := int(binary.BigEndian.Uint16(lenBuf[:2]))
		pay := make([]byte, n+16)
		if _, err := io.ReadFull(r.c, pay); err != nil {
			return 0, err
		}
		plain, err := r.aead.Open(pay[:0], r.nonce[:], pay, nil)
		if err != nil {
			return 0, fmt.Errorf("ss: bad payload tag: %w", err)
		}
		incNonce(&r.nonce)
		r.buf = plain
	}
	n := copy(p, r.buf)
	r.buf = r.buf[n:]
	return n, nil
}

// ssWriter 加密服务端 -> 客户端方向(独立的 salt/subkey, 与上行无关).
type ssWriter struct {
	c      net.Conn
	master []byte
	keyLen int
	cipher string
	once   bool
	aead   cipher.AEAD
	nonce  [12]byte
}

func (w *ssWriter) Write(p []byte) (int, error) {
	if !w.once {
		w.once = true
		salt := make([]byte, w.keyLen)
		if _, err := rand.Read(salt); err != nil {
			return 0, err
		}
		aead, err := newAEADFor(w.cipher, hkdfSHA1(w.master, salt, "ss-subkey", w.keyLen))
		if err != nil {
			return 0, err
		}
		w.aead = aead
		if _, err := w.c.Write(salt); err != nil {
			return 0, err
		}
	}
	lenBE := []byte{byte(len(p) >> 8), byte(len(p))}
	out := make([]byte, 0, 2+16+len(p)+16)
	out = w.aead.Seal(out, w.nonce[:], lenBE, nil)
	incNonce(&w.nonce)
	out = w.aead.Seal(out, w.nonce[:], p, nil)
	incNonce(&w.nonce)
	if _, err := w.c.Write(out); err != nil {
		return 0, err
	}
	return len(p), nil
}

// readSSAddr 读首段 payload 里的目标地址(SOCKS 地址格式).
func readSSAddr(r io.Reader) (string, error) {
	var atyp [1]byte
	if _, err := io.ReadFull(r, atyp[:]); err != nil {
		return "", err
	}
	switch atyp[0] {
	case 1:
		b := make([]byte, 4+2)
		if _, err := io.ReadFull(r, b); err != nil {
			return "", err
		}
		return net.JoinHostPort(net.IP(b[:4]).String(), strconv.Itoa(int(binary.BigEndian.Uint16(b[4:])))), nil
	case 4:
		b := make([]byte, 16+2)
		if _, err := io.ReadFull(r, b); err != nil {
			return "", err
		}
		return net.JoinHostPort(net.IP(b[:16]).String(), strconv.Itoa(int(binary.BigEndian.Uint16(b[16:])))), nil
	case 3:
		var l [1]byte
		if _, err := io.ReadFull(r, l[:]); err != nil {
			return "", err
		}
		b := make([]byte, int(l[0])+2)
		if _, err := io.ReadFull(r, b); err != nil {
			return "", err
		}
		return net.JoinHostPort(string(b[:l[0]]), strconv.Itoa(int(binary.BigEndian.Uint16(b[int(l[0]):])))), nil
	}
	return "", fmt.Errorf("ss: unknown atyp %d", atyp[0])
}

// ---------------- origin: 内存 blob ----------------

func blob(sizeMB int) []byte {
	b := make([]byte, sizeMB*1024*1024)
	for i := range b {
		b[i] = byte(i*7 + 3)
	}
	return b
}

func startOrigin(port int, data []byte) (*http.Server, error) {
	mux := http.NewServeMux()
	mux.HandleFunc("/blob.bin", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Content-Length", strconv.Itoa(len(data)))
		_, _ = w.Write(data)
	})
	ln, err := net.Listen("tcp", fmt.Sprintf("127.0.0.1:%d", port))
	if err != nil {
		return nil, err
	}
	srv := &http.Server{Handler: mux}
	go func() { _ = srv.Serve(ln) }()
	return srv, nil
}

// ---------------- SS 服务端 ----------------

func startSSServer(port int, password, cipherName string) (net.Listener, error) {
	keyLen, ok := keyLenFor[cipherName]
	if !ok {
		return nil, fmt.Errorf("unsupported cipher %q", cipherName)
	}
	ln, err := net.Listen("tcp", fmt.Sprintf("127.0.0.1:%d", port))
	if err != nil {
		return nil, err
	}
	master := evpBytesToKey(password, keyLen)
	go func() {
		for {
			c, err := ln.Accept()
			if err != nil {
				return
			}
			go func(c net.Conn) {
				defer c.Close()
				defer func() { _ = recover() }()
				sr, err := newSSReader(c, password, keyLen, cipherName)
				if err != nil {
					return
				}
				target, err := readSSAddr(sr)
				if err != nil {
					return
				}
				up, err := net.Dial("tcp", target)
				if err != nil {
					return
				}
				defer up.Close()
				down := &ssWriter{c: c, master: master, keyLen: keyLen, cipher: cipherName}
				done := make(chan struct{}, 2)
				go func() { _, _ = io.Copy(up, sr); done <- struct{}{} }()
				go func() { _, _ = io.Copy(down, up); done <- struct{}{} }()
				<-done
			}(c)
		}
	}()
	return ln, nil
}

// ---------------- SOCKS5 客户端 ----------------

func socksDial(socksAddr, target string) (net.Conn, error) {
	c, err := net.Dial("tcp", socksAddr)
	if err != nil {
		return nil, err
	}
	if _, err := c.Write([]byte{5, 1, 0}); err != nil {
		return nil, err
	}
	reply := make([]byte, 2)
	if _, err := io.ReadFull(c, reply); err != nil {
		return nil, err
	}
	if reply[0] != 5 || reply[1] != 0 {
		return nil, fmt.Errorf("socks: no acceptable auth")
	}
	host, portStr, err := net.SplitHostPort(target)
	if err != nil {
		return nil, err
	}
	port, err := strconv.Atoi(portStr)
	if err != nil {
		return nil, err
	}
	req := []byte{5, 1, 0}
	if ip := net.ParseIP(host); ip != nil && ip.To4() != nil {
		req = append(req, 1)
		req = append(req, ip.To4()...)
	} else {
		req = append(req, 3, byte(len(host)))
		req = append(req, host...)
	}
	req = append(req, byte(port>>8), byte(port))
	if _, err := c.Write(req); err != nil {
		return nil, err
	}
	head := make([]byte, 4)
	if _, err := io.ReadFull(c, head); err != nil {
		return nil, err
	}
	if head[1] != 0 {
		return nil, fmt.Errorf("socks: connect failed code %d", head[1])
	}
	var skip int
	switch head[3] {
	case 1:
		skip = 4
	case 4:
		skip = 16
	case 3:
		var l [1]byte
		if _, err := io.ReadFull(c, l[:]); err != nil {
			return nil, err
		}
		skip = int(l[0])
	}
	if skip > 0 {
		if _, err := io.ReadFull(c, make([]byte, skip+2)); err != nil {
			return nil, err
		}
	}
	return c, nil
}

// clientOnce 走 SOCKS 全量 GET 一个 blob, 返回 (字节, TTFB 秒, 总时长秒).
func clientOnce(socksAddr, url string) (int64, float64, float64, error) {
	target := strings.TrimPrefix(url, "http://")
	target = strings.TrimSuffix(target, "/blob.bin")
	start := time.Now()
	conn, err := socksDial(socksAddr, target)
	if err != nil {
		return 0, 0, 0, err
	}
	defer conn.Close()
	host, _, _ := net.SplitHostPort(target)
	req := fmt.Sprintf("GET /blob.bin HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n", host)
	if _, err := conn.Write([]byte(req)); err != nil {
		return 0, 0, 0, err
	}
	br := bufio.NewReaderSize(conn, 64*1024)
	// 读到 header 结束即为 TTFB(curl 的 time_starttransfer 也是"收到首字节")
	var ttfb float64
	var header []byte
	for {
		line, err := br.ReadString('\n')
		if err != nil {
			return 0, 0, 0, err
		}
		header = append(header, line...)
		if line == "\r\n" {
			break
		}
	}
	ttfb = time.Since(start).Seconds()
	if !strings.Contains(string(header), "200") {
		return 0, 0, 0, fmt.Errorf("http: %s", strings.Split(strings.TrimSpace(string(header)), "\r\n")[0])
	}
	// 必须按 Content-Length 停，不能等 EOF: 有的引擎(实测 Xray) 最后一个字节与 FIN 之间
	// 隔了约 1 秒, 读到 EOF 等于把那一秒算进墙钟, 会把它的吞吐压低一个数量级
	// (实测 16 MiB: 15.5 → 修好后接近 curl; 64 MiB 的同样现象暴露了"固定开销"特征)。
	// curl 同样按 Content-Length 停，这也是它能跑出高值的原因。
	n := int64(-1)
	for _, line := range strings.Split(string(header), "\r\n") {
		if i := strings.Index(strings.ToLower(line), "content-length:"); i == 0 {
			if v, err := strconv.ParseInt(strings.TrimSpace(line[len("content-length:"):]), 10, 64); err == nil {
				n = v
			}
		}
	}
	var got int64
	if n >= 0 {
		got, err = io.CopyN(io.Discard, br, n)
		if err == io.EOF {
			err = nil
		}
	} else {
		got, err = io.Copy(io.Discard, br)
	}
	if err != nil {
		return 0, 0, 0, err
	}
	total := time.Since(start).Seconds()
	return got, ttfb, total, nil
}

// ---------------- CPU / 端口 ----------------

func cpuChildrenSeconds() float64 {
	var ru syscall.Rusage
	if err := syscall.Getrusage(syscall.RUSAGE_CHILDREN, &ru); err != nil {
		return 0
	}
	return float64(ru.Utime.Sec) + float64(ru.Utime.Usec)/1e6 +
		float64(ru.Stime.Sec) + float64(ru.Stime.Usec)/1e6
}

func freePort() (int, error) {
	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		return 0, err
	}
	defer ln.Close()
	return ln.Addr().(*net.TCPAddr).Port, nil
}

func waitPort(port int, timeout time.Duration) bool {
	deadline := time.Now().Add(timeout)
	for time.Now().Before(deadline) {
		c, err := net.DialTimeout("tcp", fmt.Sprintf("127.0.0.1:%d", port), 300*time.Millisecond)
		if err == nil {
			c.Close()
			return true
		}
		time.Sleep(100 * time.Millisecond)
	}
	return false
}

// ---------------- 引擎配置模板(与 bench.sh 同名同参数) ----------------
//
// 注意: sc 与 go 是**两个不同的 schema**, 不能互用 —
//
//	sc  = Rust 内核(core/src/main.rs)的顶层 {"listen": "host:port", "servers": [...]}
//	      (与 ShadowCore/scripts/bench.sh 里的 sc.json 一致, 保证口径可比)
//	go  = Go 原型(cmd/shadowcore)的 {"inbounds": [{...}], "servers": [...]}
//
// 把 sc 模板喂给 Go 原型时, 它不报错也不听你给的端口, 而是静默回落到默认的 127.0.0.1:1080
// (internal/config 里只有 inbounds/servers 两个顶层键), 于是 waitPort 等不到端口、整行 FAIL.
const tmplSC = `{"listen": "127.0.0.1:@PORT@",
 "servers": [{"type": "Shadowsocks", "host": "127.0.0.1", "port": @SSPORT@,
              "password": "@PASSWORD@", "method": "@CIPHER@"}]}`

const tmplGO = `{"inbounds": [{"type": "mixed", "listen": "127.0.0.1", "port": @PORT@}],
 "servers": [{"type": "Shadowsocks", "host": "127.0.0.1", "port": @SSPORT@,
              "password": "@PASSWORD@", "method": "@CIPHER@"}]}`

const tmplSB = `{
  "log": {"level": "error"},
  "inbounds": [{"type": "socks", "listen": "127.0.0.1", "listen_port": @PORT@}],
  "outbounds": [{"type": "shadowsocks", "server": "127.0.0.1", "server_port": @SSPORT@,
                 "method": "@CIPHER@", "password": "@PASSWORD@"}]
}`

const tmplXR = `{
  "log": {"loglevel": "error"},
  "inbounds": [{"listen": "127.0.0.1", "port": @PORT@, "protocol": "socks",
                "settings": {"udp": false}}],
  "outbounds": [{"protocol": "shadowsocks", "settings": {"servers": [{
                  "address": "127.0.0.1", "port": @SSPORT@,
                  "method": "@CIPHER@", "password": "@PASSWORD@"}]}}]
}`

// ---------------- protocol matrix (proto=vless|trojan) ----------------
//
// The SS path above stays the default. For --proto=vless|trojan the server
// side is an external sing-box process (vless/trojan inbound -> direct
// outbound -> dials the client-requested origin) and the engine carries a
// matching client outbound. Plaintext VLESS / Trojan (no TLS) — the matrix
// measures the engine's datapath, not TLS handshakes; TLS variants are a
// separate knob for a later run.

// scnext/legacy parse the VLESS uuid from `password` (vmess.rs:329):
// `uuid` is bookkeeping only. Both keys set so either reader works.
const tmplSCVLESS = `{"listen": "127.0.0.1:@PORT@",
 "servers": [{"type": "VLESS", "host": "127.0.0.1", "port": @SSPORT@,
              "password": "@PASSWORD@", "uuid": "@PASSWORD@"}]}`

const tmplGOVLESS = `{"inbounds": [{"type": "mixed", "listen": "127.0.0.1", "port": @PORT@}],
 "servers": [{"type": "VLESS", "host": "127.0.0.1", "port": @SSPORT@,
              "password": "@PASSWORD@", "uuid": "@PASSWORD@"}]}`

const tmplSBVLESS = `{
  "log": {"level": "error"},
  "inbounds": [{"type": "socks", "listen": "127.0.0.1", "listen_port": @PORT@}],
  "outbounds": [{"type": "vless", "server": "127.0.0.1", "server_port": @SSPORT@,
                 "uuid": "@PASSWORD@"}]
}`

const tmplXRVLESS = `{
  "log": {"loglevel": "error"},
  "inbounds": [{"listen": "127.0.0.1", "port": @PORT@, "protocol": "socks",
                "settings": {"udp": false}}],
  "outbounds": [{"protocol": "vless", "settings": {"vnext": [{
                  "address": "127.0.0.1", "port": @SSPORT@,
                  "users": [{"id": "@PASSWORD@", "encryption": "none"}]}]}}]
}`

const tmplSCTROJAN = `{"listen": "127.0.0.1:@PORT@",
 "servers": [{"type": "Trojan", "host": "127.0.0.1", "port": @SSPORT@,
              "password": "@PASSWORD@"}]}`

const tmplGOTROJAN = `{"inbounds": [{"type": "mixed", "listen": "127.0.0.1", "port": @PORT@}],
 "servers": [{"type": "Trojan", "host": "127.0.0.1", "port": @SSPORT@,
              "password": "@PASSWORD@"}]}`

const tmplSBTROJAN = `{
  "log": {"level": "error"},
  "inbounds": [{"type": "socks", "listen": "127.0.0.1", "listen_port": @PORT@}],
  "outbounds": [{"type": "trojan", "server": "127.0.0.1", "server_port": @SSPORT@,
                 "password": "@PASSWORD@"}]
}`

const tmplXRTROJAN = `{
  "log": {"loglevel": "error"},
  "inbounds": [{"listen": "127.0.0.1", "port": @PORT@, "protocol": "socks",
                "settings": {"udp": false}}],
  "outbounds": [{"protocol": "trojan", "settings": {"servers": [{
                  "address": "127.0.0.1", "port": @SSPORT@,
                  "password": "@PASSWORD@"}]}}]
}`

// sing-box protocol server templates (server role: terminate the tunnel,
// then dial the client-requested target — same contract as the SS server).
const sbServerVLESS = `{
  "log": {"level": "error"},
  "inbounds": [{"type": "vless", "tag": "in", "listen": "127.0.0.1",
                "listen_port": @SSPORT@, "users": [{"uuid": "@PASSWORD@"}]}],
  "outbounds": [{"type": "direct", "tag": "d"}]
}`

const sbServerTROJAN = `{
  "log": {"level": "error"},
  "inbounds": [{"type": "trojan", "tag": "in", "listen": "127.0.0.1",
                "listen_port": @SSPORT@, "users": [{"password": "@PASSWORD@"}]}],
  "outbounds": [{"type": "direct", "tag": "d"}]
}`

// ---------------- run ----------------

type roundStat struct {
	bytes int64
	ttfb  float64
	wall  float64
}

func runRound(socksPort, originPort int, conns int) (roundStat, error) {
	type res struct {
		n    int64
		ttfb float64
		wall float64
		err  error
	}
	ch := make(chan res, conns)
	for i := 0; i < conns; i++ {
		go func() {
			n, ttfb, wall, err := clientOnce(fmt.Sprintf("127.0.0.1:%d", socksPort),
				fmt.Sprintf("http://127.0.0.1:%d/blob.bin", originPort))
			ch <- res{n, ttfb, wall, err}
		}()
	}
	var st roundStat
	var firstErr error
	for i := 0; i < conns; i++ {
		r := <-ch
		if r.err != nil {
			if firstErr == nil {
				firstErr = r.err
			}
			continue
		}
		st.bytes += r.n
		if i == 0 {
			st.ttfb = r.ttfb
		}
		if r.wall > st.wall {
			st.wall = r.wall
		}
	}
	if firstErr != nil && st.bytes == 0 {
		return st, firstErr
	}
	return st, nil
}

func median(xs []float64) float64 {
	if len(xs) == 0 {
		return 0
	}
	s := append([]float64(nil), xs...)
	sort.Float64s(s)
	return s[len(s)/2]
}

// ---------------- ClientBench contract rows (MERGE §4) ----------------
//
// --json <path> writes one socks_core_throughput object per engine,
// with per-concurrency entries in results[]. Identity (sha256/cdhash/
// version), window baseline and real exit codes are preserved so the
// Windows `import-throughput` importer accepts them as-is.

type tpResult struct {
	Concurrency int     `json:"concurrency"`
	MedianBps   float64 `json:"median_bytes_per_s"`
	CpuSPerGib  float64 `json:"cpu_s_per_gib"`
	SpreadPct   float64 `json:"spread_pct"`
	TtfbMs      float64 `json:"ttfb_ms,omitempty"`
}

type tpRow struct {
	CellID           string         `json:"cell_id"`
	Platform         string         `json:"platform"`
	MeasurementClass string         `json:"measurement_class"`
	ComparisonClass  string         `json:"comparison_class"`
	Harness          map[string]any `json:"harness"`
	Engine           map[string]any `json:"engine"`
	Path             map[string]any `json:"path"`
	Params           map[string]any `json:"params"`
	Results          []tpResult     `json:"results,omitempty"`
	Window           map[string]any `json:"window"`
	ExitCode         int            `json:"exit_code"`
	Status           string         `json:"status,omitempty"`
	Reason           string         `json:"reason,omitempty"`
}

func sha256File(p string) string {
	b, err := os.ReadFile(p)
	if err != nil {
		return ""
	}
	sum := sha256.Sum256(b)
	return hex.EncodeToString(sum[:])
}

// engineVersion probes --version/version/-version, first non-empty line.
func engineVersion(bin string) string {
	for _, flag := range [][]string{{"--version"}, {"version"}, {"-version"}, {"-v"}} {
		ctx, cancel := context.WithTimeout(context.Background(), 5*time.Second)
		out, err := exec.CommandContext(ctx, bin, flag...).CombinedOutput()
		cancel()
		if err != nil {
			continue // flags that error out (e.g. sing-box --version) print usage text, not a version
		}
		for _, ln := range strings.Split(string(out), "\n") {
			if ln = strings.TrimSpace(ln); ln != "" {
				return ln
			}
		}
	}
	return ""
}

// cdhash of the code signature, if any (`codesign -dv` prints CDHash=…).
func cdhash(bin string) string {
	out, _ := exec.Command("codesign", "-dv", bin).CombinedOutput()
	for _, ln := range strings.Split(string(out), "\n") {
		if i := strings.Index(ln, "CDHash="); i >= 0 {
			return strings.TrimSpace(ln[i+7:])
		}
	}
	return ""
}

func loadavg1m() float64 {
	out, err := exec.Command("sysctl", "-n", "vm.loadavg").Output()
	if err != nil {
		return 0
	}
	f := strings.Fields(strings.Trim(string(out), "{} \n"))
	if len(f) == 0 {
		return 0
	}
	v, _ := strconv.ParseFloat(f[0], 64)
	return v
}

func gitRev() string {
	out, err := exec.Command("git", "rev-parse", "--short", "HEAD").Output()
	if err != nil {
		return ""
	}
	return strings.TrimSpace(string(out))
}

func spreadPct(speeds []float64) float64 {
	if len(speeds) == 0 {
		return 0
	}
	lo, hi := speeds[0], speeds[0]
	for _, s := range speeds {
		if s < lo {
			lo = s
		}
		if s > hi {
			hi = s
		}
	}
	m := median(speeds)
	if m == 0 {
		return 0
	}
	return (hi - lo) / m * 100
}

// rowAcc accumulates one engine's per-concurrency results across the run.
type rowAcc struct {
	spec    rowSpec
	results []tpResult
	status  string
	reason  string
}

func statsOf(rounds []roundStat, cpuS float64, conns, sizeMB int) tpResult {
	speeds := make([]float64, 0, len(rounds))
	ttfbs := make([]float64, 0, len(rounds))
	for _, r := range rounds {
		if r.wall > 0 {
			speeds = append(speeds, float64(r.bytes)/r.wall)
		}
		if conns == 1 {
			ttfbs = append(ttfbs, r.ttfb*1000)
		}
	}
	gb := float64(sizeMB) * float64(conns) / 1024
	res := tpResult{
		Concurrency: conns,
		MedianBps:   median(speeds),
		SpreadPct:   spreadPct(speeds),
	}
	if gb > 0 {
		res.CpuSPerGib = cpuS / gb
	}
	if len(ttfbs) > 0 {
		res.TtfbMs = median(ttfbs)
	}
	return res
}

func report(name string, cpuS float64, conns, sizeMB int, rounds []roundStat) {
	speeds := make([]float64, 0, len(rounds))
	ttfbs := make([]float64, 0, len(rounds))
	for _, r := range rounds {
		if r.wall > 0 {
			speeds = append(speeds, float64(r.bytes)/r.wall/1048576)
		}
		if conns == 1 {
			ttfbs = append(ttfbs, r.ttfb*1000)
		}
	}
	mb := median(speeds)
	gb := float64(sizeMB) * float64(conns) / 1024
	cpuPerGB := 0.0
	if gb > 0 {
		cpuPerGB = cpuS / gb
	}
	ttfb := "         -"
	if len(ttfbs) > 0 {
		ttfb = fmt.Sprintf("%8.1f ms", median(ttfbs))
	}
	fmt.Printf("  %-11s %8.1f MB/s %s   %7.2f CPU-s/GB\n", name, mb, ttfb, cpuPerGB)
}

// ---------------- 多行模式的数据结构与单行执行 ----------------

// stringList 让 --row 可以重复给(flag.Value)。
type stringList []string

func (s *stringList) String() string { return strings.Join(*s, ",") }
func (s *stringList) Set(v string) error {
	*s = append(*s, v)
	return nil
}

// rowSpec 一行 = 一个引擎。
type rowSpec struct {
	name string // 行标签
	bin  string // 引擎二进制
	args string // 配置路径之前的参数(空格分隔, 如 "run -c")
	cfg  string // 配置模板: sc|go|sb|xr, 或 @文件
}

func tmplFor(cfg, proto string) (string, error) {
	switch proto {
	case "vless":
		switch cfg {
		case "sc":
			return tmplSCVLESS, nil
		case "go":
			return tmplGOVLESS, nil
		case "sb":
			return tmplSBVLESS, nil
		case "xr":
			return tmplXRVLESS, nil
		}
	case "trojan":
		switch cfg {
		case "sc":
			return tmplSCTROJAN, nil
		case "go":
			return tmplGOTROJAN, nil
		case "sb":
			return tmplSBTROJAN, nil
		case "xr":
			return tmplXRTROJAN, nil
		}
	case "shadowsocks":
		switch cfg {
		case "sc":
			return tmplSC, nil
		case "go":
			return tmplGO, nil
		case "sb":
			return tmplSB, nil
		case "xr":
			return tmplXR, nil
		}
	default:
		return "", fmt.Errorf("unknown proto %q (shadowsocks|vless|trojan)", proto)
	}
	b, err := os.ReadFile(cfg)
	if err != nil {
		return "", fmt.Errorf("read config template: %w", err)
	}
	return string(b), nil
}

// startProtoServer spawns the external sing-box protocol server for
// --proto=vless|trojan. Returns nil for shadowsocks (in-process server).
func startProtoServer(proto string, port int, secret string) (*exec.Cmd, error) {
	var tmpl string
	switch proto {
	case "vless":
		tmpl = sbServerVLESS
	case "trojan":
		tmpl = sbServerTROJAN
	default:
		return nil, nil
	}
	singbox, err := exec.LookPath("sing-box")
	if err != nil {
		return nil, fmt.Errorf("sing-box not in PATH (needed as %s server): %w", proto, err)
	}
	cfg := strings.NewReplacer("@SSPORT@", strconv.Itoa(port),
		"@PASSWORD@", secret).Replace(tmpl)
	cfgPath := fmt.Sprintf("%s/sbench-server-%s-%d.json", os.TempDir(), proto, port)
	if err := os.WriteFile(cfgPath, []byte(cfg), 0o600); err != nil {
		return nil, err
	}
	cmd := exec.Command(singbox, "run", "-c", cfgPath)
	logPath := fmt.Sprintf("%s/sbench-server-%s-%d.log", os.TempDir(), proto, port)
	f, _ := os.Create(logPath)
	cmd.Stdout, cmd.Stderr = f, f
	if err := cmd.Start(); err != nil {
		return nil, err
	}
	return cmd, nil
}

// runRowOne 一个并发度下跑一行: 启引擎 -> warm-up -> RUNS 轮 -> 杀引擎 -> 报数。
// 引擎 CPU 用 RUSAGE_CHILDREN 增量(引擎是唯一的子进程), 与 bench.sh 的"只算客户端"不同,
// 这里算的正是引擎自己 —— 对"哪个引擎更省 CPU"这个问题这才是直接答案。
// 返回值: (本轮统计, 状态, 原因)。status=="" 表示 pass。
func runRowOne(r rowSpec, conns, originPort, ssPort int, password, cipherName, proto string,
	runs, warmup int, startup time.Duration, sizeMB int) (tpResult, string, string) {
	if _, err := os.Stat(r.bin); err != nil {
		fmt.Printf("  %-11s FAIL binary missing: %v\n", r.name, err)
		return tpResult{}, "unavailable", "engine_binary_missing"
	}
	tmpl, err := tmplFor(r.cfg, proto)
	if err != nil {
		fmt.Printf("  %-11s no config template: %v\n", r.name, err)
		return tpResult{}, "unsupported", "no_config_template"
	}
	port, err := freePort()
	if err != nil {
		return tpResult{}, "fail", "no_free_port"
	}
	cfg := strings.NewReplacer("@PORT@", strconv.Itoa(port), "@SSPORT@", strconv.Itoa(ssPort),
		"@PASSWORD@", password, "@CIPHER@", cipherName).Replace(tmpl)
	cfgPath := fmt.Sprintf("%s/sbench-%s-%d.json", os.TempDir(), r.name, port)
	if err := os.WriteFile(cfgPath, []byte(cfg), 0o600); err != nil {
		fmt.Printf("  %-11s write config: %v\n", r.name, err)
		return tpResult{}, "fail", "config_write_failed"
	}
	logPath := fmt.Sprintf("%s/sbench-%s-%d.log", os.TempDir(), r.name, port)
	logFile, _ := os.Create(logPath)
	cmd := exec.Command(r.bin, append(strings.Fields(r.args), cfgPath)...)
	cmd.Stdout, cmd.Stderr = logFile, logFile
	cmd.WaitDelay = 3 * time.Second // 引擎杀不掉时不让 Wait 挂住
	cpuBefore := cpuChildrenSeconds()
	if err := cmd.Start(); err != nil {
		fmt.Printf("  %-11s FAIL to start: %v\n", r.name, err)
		return tpResult{}, "fail", "engine_start_failed"
	}
	if !waitPort(port, startup) {
		fmt.Printf("  %-11s FAIL to start (log tail)\n", r.name)
		b, _ := os.ReadFile(logPath)
		lines := strings.Split(strings.TrimSpace(string(b)), "\n")
		for i := max(0, len(lines)-5); i < len(lines); i++ {
			fmt.Printf("    %s\n", lines[i])
		}
		_ = cmd.Process.Kill()
		_ = cmd.Wait()
		return tpResult{}, "fail", "engine_listen_timeout"
	}
	// 冷启动会拖低第一轮(实测 xray 首轮 29.6 MB/s vs 后续 170+), 所以先跑丢弃的 warm-up 轮
	for w := 0; w < warmup; w++ {
		if _, err := runRound(port, originPort, conns); err != nil {
			fmt.Printf("  %-11s warm-up failed: %v\n", r.name, err)
		}
	}
	rounds := make([]roundStat, 0, runs)
	hadErr := false
	for i := 0; i < runs; i++ {
		st, err := runRound(port, originPort, conns)
		if err != nil {
			hadErr = true
			fmt.Printf("  %-11s round %d failed: %v\n", r.name, i+1, err)
		}
		rounds = append(rounds, st)
	}
	_ = cmd.Process.Kill()
	_ = cmd.Wait()
	logFile.Close()
	cpuDelta := cpuChildrenSeconds() - cpuBefore
	report(r.name, cpuDelta, conns, sizeMB, rounds)
	// 不往 TMPDIR 里积垃圾: 配置每次都不同(端口随机), 用完即删。
	// 日志只在"这一行跑出了数"时删 —— 失败时留着, 便于按提示看 log tail。
	_ = os.Remove(cfgPath)
	success := false
	for _, st := range rounds {
		if st.bytes > 0 {
			success = true
			break
		}
	}
	if success {
		_ = os.Remove(logPath)
	}
	res := statsOf(rounds, cpuDelta, conns, sizeMB)
	if !success {
		return res, "fail", "zero_throughput_all_rounds"
	}
	if hadErr {
		return res, "fail", "some_rounds_failed"
	}
	return res, "", ""
}

// ---------------- run ----------------

func run(args []string) int {
	fs := flag.NewFlagSet("run", flag.ExitOnError)
	sizeMB := fs.Int("size-mb", 64, "payload size in MiB")
	runs := fs.Int("runs", 5, "rounds per row, median is reported")
	connsList := fs.String("conns", "1 8", "concurrent connections per round")
	cipherName := fs.String("cipher", "aes-256-gcm", "AEAD cipher (aes-256-gcm | aes-128-gcm | chacha20-ietf-poly1305)")
	protoName := fs.String("proto", "shadowsocks", "tunnel protocol: shadowsocks (in-process server) | vless | trojan (sing-box server)")
	password := fs.String("password", "shadowcore-bench", "Shadowsocks/Trojan password")
	uuid := fs.String("uuid", "11111111-2222-3333-4444-555555555555", "VLESS uuid")
	engName := fs.String("engine-name", "engine", "row label (single-row mode)")
	engBin := fs.String("engine-bin", "", "engine binary (single-row mode; empty = only direct)")
	engCfg := fs.String("engine-config", "sc", "config template for single-row mode: sc|go|sb|xr|@file")
	engArg := fs.String("engine-args", "-config", "engine args before the config path (space separated, e.g. \"run -c\")")
	var rowFlags stringList
	fs.Var(&rowFlags, "row", "repeatable row: \"name|bin|args|cfg\" (cfg: sc|go|sb|xr), e.g. "+
		"--row \"Xray|/var/jb/usr/bin/xray|-c|xr\"")
	warmup := fs.Int("warmup", 1, "discarded warm-up rounds per engine (cold start skews round 1)")
	startup := fs.Duration("startup-timeout", 10*time.Second, "engine startup timeout")
	// 诊断用: 不自起 SS 服务端, 改用外部一个(如 sing-box) —— 用来把"客户端慢"与"我的
	// SS 服务端与某引擎合不来"分开。
	ssExternal := fs.String("ss-external", "", "use this existing SS server (host:port) instead of starting one")
	jsonPath := fs.String("json", "", "append ClientBench contract rows (socks_core_throughput JSONL) to this file")
	if err := fs.Parse(args); err != nil {
		return 2
	}

	// 多行模式: 一个进程里跑完所有行, 共用同一个 origin + SS 服务端实例
	var rows []rowSpec
	for _, spec := range rowFlags {
		parts := strings.Split(spec, "|")
		if len(parts) != 4 {
			fmt.Fprintf(os.Stderr, "sbench: bad --row %q (want name|bin|args|cfg)\n", spec)
			return 2
		}
		rows = append(rows, rowSpec{name: parts[0], bin: parts[1], args: parts[2], cfg: parts[3]})
	}
	if *engBin != "" {
		rows = append(rows, rowSpec{name: *engName, bin: *engBin, args: *engArg, cfg: *engCfg})
	}

	originPort, err := freePort()
	if err != nil {
		return 2
	}
	ssPort, err := freePort()
	if err != nil {
		return 2
	}
	data := blob(*sizeMB)
	if _, err := startOrigin(originPort, data); err != nil {
		fmt.Fprintf(os.Stderr, "sbench: origin: %v\n", err)
		return 2
	}
	secret := *password
	if *protoName == "vless" {
		secret = *uuid
	}
	var protoSrv *exec.Cmd
	if *ssExternal != "" {
		host, portStr, err := net.SplitHostPort(*ssExternal)
		if err != nil {
			fmt.Fprintf(os.Stderr, "sbench: bad --ss-external: %v\n", err)
			return 2
		}
		_ = host
		ssPort, _ = strconv.Atoi(portStr)
		fmt.Printf("[sbench] using external SS server %s\n", *ssExternal)
	} else if *protoName == "shadowsocks" {
		if _, err := startSSServer(ssPort, *password, *cipherName); err != nil {
			fmt.Fprintf(os.Stderr, "sbench: ss server: %v\n", err)
			return 2
		}
	} else {
		var err error
		protoSrv, err = startProtoServer(*protoName, ssPort, secret)
		if err != nil {
			fmt.Fprintf(os.Stderr, "sbench: %s server: %v\n", *protoName, err)
			return 2
		}
		defer func() { _ = protoSrv.Process.Kill(); _ = protoSrv.Wait() }()
		if !waitPort(ssPort, 10*time.Second) {
			fmt.Fprintf(os.Stderr, "sbench: %s server never listened on :%d\n", *protoName, ssPort)
			return 2
		}
	}
	fmt.Printf("[sbench] origin :%d  %s :%d (%s)  payload %d MiB  runs %d  conns [%s]\n",
		originPort, *protoName, ssPort, *cipherName, *sizeMB, *runs, *connsList)
	if *protoName == "shadowsocks" {
		fmt.Printf("[sbench] single process: origin + SS server + SOCKS client (self-contained)\n")
	} else {
		fmt.Printf("[sbench] origin in-process; %s server = sing-box subprocess\n", *protoName)
	}

	// contract-row accumulator: one JSON object per engine, results keyed by
	// concurrency. The direct baseline doubles as the row's window health.
	acc := map[string]*rowAcc{}
	var accOrder []string
	directBase := map[int]float64{}

	for _, connsStr := range strings.Fields(*connsList) {
		conns, err := strconv.Atoi(connsStr)
		if err != nil || conns <= 0 {
			fmt.Fprintf(os.Stderr, "sbench: bad conns %q\n", connsStr)
			return 2
		}
		fmt.Printf("\n[sbench] throughput, %d concurrent connection(s), median of %d\n", conns, *runs)

		// direct 基线(不经过任何代理): 与 bench.sh 一样按 conns 并发真跑, 不能用单发乘 conns 抵
		if connsStr == strings.Fields(*connsList)[0] {
			rounds := make([]roundStat, 0, *runs)
			for r := 0; r < *runs; r++ {
				tr := &http.Transport{MaxIdleConnsPerHost: conns, DisableKeepAlives: true}
				client := &http.Client{Transport: tr}
				type one struct {
					n    int64
					wall float64
				}
				ch := make(chan one, conns)
				for i := 0; i < conns; i++ {
					go func() {
						t0 := time.Now()
						resp, err := client.Get(fmt.Sprintf("http://127.0.0.1:%d/blob.bin", originPort))
						if err != nil {
							ch <- one{}
							return
						}
						n, _ := io.Copy(io.Discard, resp.Body)
						resp.Body.Close()
						ch <- one{n: n, wall: time.Since(t0).Seconds()}
					}()
				}
				var st roundStat
				for i := 0; i < conns; i++ {
					o := <-ch
					st.bytes += o.n
					if o.wall > st.wall {
						st.wall = o.wall
					}
				}
				tr.CloseIdleConnections()
				rounds = append(rounds, st)
			}
			report("direct", 0, conns, *sizeMB, rounds)
			directBase[conns] = statsOf(rounds, 0, conns, *sizeMB).MedianBps
		}

		for _, row := range rows {
			res, status, reason := runRowOne(row, conns, originPort, ssPort, secret, *cipherName, *protoName, *runs, *warmup, *startup, *sizeMB)
			a, ok := acc[row.name]
			if !ok {
				a = &rowAcc{spec: row}
				acc[row.name] = a
				accOrder = append(accOrder, row.name)
			}
			a.results = append(a.results, res) // partial data stays evidence even on fail
			if status != "" && a.status == "" {
				a.status, a.reason = status, reason
			}
		}
	}

	fmt.Printf("\n[sbench] CPU-s/GB 只算引擎进程(子进程 rusage 增量); origin+SS 服务端与客户端同进程, 不单独计。\n")

	if *jsonPath != "" {
		cipherLabel := *cipherName
		if *protoName != "shadowsocks" {
			cipherLabel = "none" // vless/trojan carry no AEAD cipher field
		}
		writeContractRows(*jsonPath, accOrder, acc, directBase,
			*protoName, cipherLabel, *sizeMB, *runs, *warmup, strings.Fields(*connsList))
	}
	return 0
}

// writeContractRows emits one socks_core_throughput object per engine —
// the exact schema `clientbench import-throughput` validates.
func writeContractRows(path string, order []string, acc map[string]*rowAcc,
	directBase map[int]float64, protoName, cipherName string, sizeMB, runs, warmup int, connsList []string) {
	f, err := os.OpenFile(path, os.O_CREATE|os.O_APPEND|os.O_WRONLY, 0o644)
	if err != nil {
		fmt.Fprintf(os.Stderr, "sbench: --json open: %v\n", err)
		return
	}
	defer f.Close()
	enc := json.NewEncoder(f)
	baseKeys := make([]int, 0, len(directBase))
	for k := range directBase {
		baseKeys = append(baseKeys, k)
	}
	sort.Ints(baseKeys)
	baseScalar := 0.0
	basePerConns := map[string]float64{}
	for _, k := range baseKeys {
		if baseScalar == 0 {
			baseScalar = directBase[k]
		}
		basePerConns[strconv.Itoa(k)] = directBase[k]
	}
	var concs []int
	for _, s := range connsList {
		if v, err := strconv.Atoi(s); err == nil {
			concs = append(concs, v)
		}
	}
	rev := gitRev()
	for i, name := range order {
		a := acc[name]
		row := tpRow{
			CellID:           fmt.Sprintf("tp-%04d", i+1),
			Platform:         "macos",
			MeasurementClass: "socks_core_throughput",
			ComparisonClass:  "macos-socks-core-throughput",
			Harness:          map[string]any{"name": "sbench", "rev": rev},
			Engine: map[string]any{
				"name": name, "sha256": sha256File(a.spec.bin),
				"version": engineVersion(a.spec.bin),
				"cdhash":  cdhash(a.spec.bin),
			},
			Path: map[string]any{
				"client_edge": "socks5", "tunnel": protoName,
				"cipher": cipherName, "outbound_directness": "tunnel",
			},
			Params: map[string]any{
				"payload_bytes": int64(sizeMB) * 1048576, "runs": runs,
				"warmup": warmup, "concurrency": concs,
			},
			Window: map[string]any{
				"loadavg_1m":                     loadavg1m(),
				"direct_baseline_bytes_per_s":    baseScalar,
				"direct_baseline_by_concurrency": basePerConns,
				"os": runtime.GOOS, "arch": runtime.GOARCH,
			},
			Results:  a.results,
			ExitCode: 0,
		}
		if a.status != "" {
			row.Status = a.status
			row.Reason = a.reason
			row.ExitCode = 1
		} else if len(a.results) == 0 {
			row.Status = "fail"
			row.Reason = "no_results"
			row.ExitCode = 1
		}
		if err := enc.Encode(row); err != nil {
			fmt.Fprintf(os.Stderr, "sbench: --json encode %s: %v\n", name, err)
		}
	}
	fmt.Printf("[sbench] contract rows appended to %s (%d engines)\n", path, len(order))
}

func max(a, b int) int {
	if a > b {
		return a
	}
	return b
}

// ---------------- serve ----------------

func serve(args []string) int {
	fs := flag.NewFlagSet("serve", flag.ExitOnError)
	originPort := fs.Int("origin-port", 0, "origin port")
	ssPort := fs.Int("ss-port", 0, "shadowsocks port")
	sizeMB := fs.Int("size-mb", 64, "blob size in MiB")
	cipherName := fs.String("cipher", "aes-256-gcm", "AEAD cipher (aes-256-gcm | aes-128-gcm | chacha20-ietf-poly1305)")
	password := fs.String("password", "shadowcore-bench", "Shadowsocks password")
	if err := fs.Parse(args); err != nil {
		return 2
	}
	if _, err := startOrigin(*originPort, blob(*sizeMB)); err != nil {
		fmt.Fprintf(os.Stderr, "sbench: origin: %v\n", err)
		return 1
	}
	if _, err := startSSServer(*ssPort, *password, *cipherName); err != nil {
		fmt.Fprintf(os.Stderr, "sbench: ss: %v\n", err)
		return 1
	}
	fmt.Printf("[sbench] serving origin :%d and ss :%d (%s)\n", *originPort, *ssPort, *cipherName)
	select {}
}

// ---------------- selftest: 上机自检 ----------------
//
// 跑分前把每一环先验一遍, 每条都给"能/不能 + 原因"。设备上没有 dyld_info/otool/file,
// 所以 Mach-O 的检查由本程序自己解析(darwin 平台上没问题的纯 Go 逻辑)。

const (
	lcBuildVersion = 0x32
	// 注意: 0x24 是 LC_VERSION_MIN_MACOSX, 0x25 才是 LC_VERSION_MIN_IPHONEOS。
	// 这两个极易写反(自己就踩过), 写反的后果是把 iOS 二进制报成 macOS 或反之。
	lcVersionMinMacOSX = 0x24
	lcVersionMinIPhone = 0x25
	lcCodeSignature    = 0x1d
	lcSegment64        = 0x19
	lcEncryptionInfo64 = 0x2c
	platformMacOS      = 1
	platformIOS        = 2
	cputypeArm64       = 0x0100000C
	machMagic64        = 0xFEEDFACF
	// iOS arm64 的页大小。段的 vmaddr/fileoff 必须按它对齐, 否则 dyld 映射段时会失败。
	darwinPageSize = 16384
)

type machInfo struct {
	ok          bool
	err         string
	cpuOK       bool
	isIOS       bool
	hasPlatform bool
	signed      bool
	minos       string
	size        int64
	cryptid     uint32   // LC_ENCRYPTION_INFO_64 的 cryptid; 非 0 表示声明成加密的, iOS 会试图解密而失败
	badAlign    []string // 未按页对齐的段
}

func parseMach(path string) machInfo {
	f, err := os.Open(path)
	if err != nil {
		return machInfo{err: err.Error()}
	}
	defer f.Close()
	st, err := f.Stat()
	if err != nil {
		return machInfo{err: err.Error()}
	}
	head := make([]byte, 32)
	if _, err := io.ReadFull(f, head); err != nil {
		return machInfo{err: err.Error(), size: st.Size()}
	}
	m := machInfo{size: st.Size()}
	if binary.LittleEndian.Uint32(head[0:4]) != machMagic64 {
		return machInfo{err: "not a 64-bit Mach-O (可能没装成功/是脚本)", size: st.Size()}
	}
	m.cpuOK = binary.LittleEndian.Uint32(head[4:8]) == cputypeArm64
	ncmds := binary.LittleEndian.Uint32(head[16:20])
	if _, err := f.Seek(32, io.SeekStart); err != nil {
		return machInfo{err: err.Error(), size: st.Size()}
	}
	for i := uint32(0); i < ncmds; i++ {
		cmdBuf := make([]byte, 8)
		if _, err := io.ReadFull(f, cmdBuf); err != nil {
			return machInfo{err: "load commands 截断", size: st.Size()}
		}
		cmd := binary.LittleEndian.Uint32(cmdBuf[0:4])
		sz := binary.LittleEndian.Uint32(cmdBuf[4:8])
		rest := make([]byte, int(sz)-8)
		if sz < 8 {
			return machInfo{err: "bad load command", size: st.Size()}
		}
		if _, err := io.ReadFull(f, rest); err != nil {
			return machInfo{err: "load commands 截断", size: st.Size()}
		}
		switch cmd {
		case lcSegment64:
			// 只检查"会不会妨碍 iOS 加载"的两项: 段地址与文件偏移的页对齐。
			// (filesize 不必是页的整数倍 —— dyld 自己会向上取整; 一开始我判错了这一点。)
			if len(rest) >= 48 {
				segname := strings.TrimRight(string(rest[0:16]), "\x00")
				vmaddr := binary.LittleEndian.Uint64(rest[16:24])
				fileoff := binary.LittleEndian.Uint64(rest[32:40])
				if segname != "__PAGEZERO" &&
					(vmaddr%darwinPageSize != 0 || fileoff%darwinPageSize != 0) {
					m.badAlign = append(m.badAlign, fmt.Sprintf("%s(vm%%16K=%#x,fo%%16K=%#x)",
						segname, vmaddr%darwinPageSize, fileoff%darwinPageSize))
				}
			}
		case lcEncryptionInfo64:
			if len(rest) >= 12 {
				m.cryptid = binary.LittleEndian.Uint32(rest[8:12])
			}
		case lcBuildVersion:
			if len(rest) >= 8 {
				plat := binary.LittleEndian.Uint32(rest[0:4])
				min := binary.LittleEndian.Uint32(rest[4:8])
				m.hasPlatform = true
				m.isIOS = plat == platformIOS
				m.minos = fmt.Sprintf("%d.%d", min>>16, (min>>8)&0xff)
				if plat == platformMacOS {
					m.minos += "(macOS!)"
				}
			}
		case lcVersionMinMacOSX:
			m.hasPlatform = true
			m.isIOS = false
			if len(rest) >= 4 {
				v := binary.LittleEndian.Uint32(rest[0:4])
				m.minos = fmt.Sprintf("%d.%d(macOS!)", v>>16, (v>>8)&0xff)
			}
		case lcVersionMinIPhone:
			m.hasPlatform = true
			m.isIOS = true
			if len(rest) >= 4 {
				v := binary.LittleEndian.Uint32(rest[0:4])
				m.minos = fmt.Sprintf("%d.%d", v>>16, (v>>8)&0xff)
			}
		case lcCodeSignature:
			m.signed = true
		}
	}
	m.ok = true
	return m
}

// execProbe 真的跑一下: 这是唯一能验证 trustcache/entitlements 生效的办法。
// WaitDelay 是必需的: 被 kill 的子进程若留下管道未关, CombinedOutput 会一直等,
// 整个自检就卡住了(改过平台号的二进制在 macOS 上跑就会这样)。
func execProbe(path string, args []string) (bool, string) {
	ctx, cancel := context.WithTimeout(context.Background(), 8*time.Second)
	defer cancel()
	cmd := exec.CommandContext(ctx, path, args...)
	cmd.WaitDelay = 2 * time.Second
	out, err := cmd.CombinedOutput()
	first := ""
	for _, l := range strings.Split(strings.TrimSpace(string(out)), "\n") {
		if strings.TrimSpace(l) != "" {
			first = strings.TrimSpace(l)
			break
		}
	}
	if ctx.Err() == context.DeadlineExceeded {
		return true, "ran (timeout, 属正常: 它是常驻进程)"
	}
	if err != nil && first == "" {
		return false, err.Error()
	}
	if len(first) > 90 {
		first = first[:90] + "..."
	}
	return true, first
}

var selftestBins = []struct {
	name  string
	probe []string
}{
	{"sbench", nil}, // 无参 -> 打印 usage 并返回 2, 能跑就说明可执行
	{"shadowbench-dev", nil},
	{"shadowcore", []string{"-version"}},
	{"shadowcore-go", []string{"-version"}},
	{"sing-box", []string{"version"}},
	{"xray", []string{"version"}},
	{"pttool", nil},
}

func selftest(args []string) int {
	fs := flag.NewFlagSet("selftest", flag.ExitOnError)
	binDir := fs.String("bin-dir", "/var/jb/usr/bin", "where the binaries live")
	fallback := fs.String("fallback-bin-dir", "/var/root/ShadowBench", "used when the first dir has no sbench")
	// exec 探针默认开: 只有真跑一次才能验证 trustcache/entitlements 生效。
	// 但**在 macOS 上对本机跑自检时应该跳过** — 平台号是 iOS 的 Go 二进制在 macOS 上
	// 会被启动却不退出(实测), 探针会挂; 那个环境本来也代表不了设备。
	skipExec := fs.Bool("skip-exec", false, "only inspect the binaries, do not run them")
	if err := fs.Parse(args); err != nil {
		return 2
	}
	dir := *binDir
	if _, err := os.Stat(filepath.Join(dir, "sbench")); err != nil {
		if _, err2 := os.Stat(filepath.Join(*fallback, "sbench")); err2 == nil {
			dir = *fallback
		}
	}
	fail := 0
	fmt.Printf("[selftest] bin dir: %s\n\n== 1) 越狱环境\n", dir)
	if fi, err := os.Stat("/var/jb/usr/bin/jbctl"); err == nil && fi.Mode()&0o111 != 0 {
		fmt.Println("  jbctl               rootless (Dopamine) ✓")
	} else if _, err := os.Stat("/var/jb"); err == nil {
		fmt.Println("  jbctl               /var/jb 存在但 jbctl 不可执行 -> 手动加 trustcache")
	} else {
		fmt.Println("  jbctl               没有 /var/jb -> 可能是 rootful; 用 trustcache.txt 清单")
	}

	fmt.Printf("\n== 2) 二进制（CPU/平台/签名/能不能跑）\n")
	for _, b := range selftestBins {
		p := filepath.Join(dir, b.name)
		fi, err := os.Stat(p)
		if err != nil {
			fmt.Printf("  %-16s MISSING\n", b.name)
			fail++
			continue
		}
		m := parseMach(p)
		status := ""
		if !m.ok {
			status = "✗ " + m.err
			fail++
		} else {
			if !m.cpuOK {
				status = "✗ 不是 arm64; "
				fail++
			}
			if m.hasPlatform && !m.isIOS {
				status += "✗ 平台不是 iOS; "
				fail++
			}
			if !m.signed {
				status += "✗ 无代码签名; "
				fail++
			}
		}
		fmt.Printf("  %-16s %8.1fM  %s minos=%s\n", b.name, float64(m.size)/1048576,
			map[bool]string{true: "arm64/iOS", false: "?"}[m.cpuOK && m.isIOS], m.minos)
		if m.ok {
			// 能不能被 iOS 加载: 平台/码签在下面判, 这里先把"加密标志"与"页对齐"报出来
			load := "load:ok"
			if m.cryptid != 0 {
				load = fmt.Sprintf("load:!cryptid=%d(iOS 会尝试解密而失败)", m.cryptid)
				fail++
			}
			if len(m.badAlign) > 0 {
				load += " !未页对齐:" + strings.Join(m.badAlign, ",")
				fail++
			}
			fmt.Printf("      %s\n", load)
		}
		if status != "" {
			fmt.Printf("      %s\n", strings.TrimRight(status, " ;"))
		}
		if *skipExec {
			continue
		}
		if fi.Mode()&0o111 == 0 {
			fmt.Printf("      ✗ 没有可执行位\n")
			fail++
			continue
		}
		ok, msg := execProbe(p, b.probe)
		if ok {
			fmt.Printf("      跑得起来 ✓  %s\n", msg)
		} else {
			fmt.Printf("      ✗ 跑不起来: %s\n         (多半是 trustcache/entitlements: jbctl trustcache add %s)\n", msg, p)
			fail++
		}
	}

	fmt.Printf("\n== 3) 原版行（组件级外挂, 需砸壳 PacketTunnel）\n")
	cands := []string{filepath.Join(filepath.Dir(dir), "share/shadowbench/PacketTunnel"),
		"/var/jb/usr/share/shadowbench/PacketTunnel"}
	found := ""
	for _, c := range cands {
		if _, err := os.Stat(c); err == nil {
			found = c
			break
		}
	}
	if found != "" {
		m := parseMach(found)
		if m.ok && m.isIOS {
			fmt.Printf("  PacketTunnel        ✓ %s (%.1fM, minos=%s)\n", found, float64(m.size)/1048576, m.minos)
		} else {
			fmt.Printf("  PacketTunnel        在 %s 但解析异常: %s\n", found, m.err)
		}
	} else {
		fmt.Printf("  未找到 PacketTunnel -> 原版那一行跑不了; 把砸壳 appex 放到 /var/jb/usr/share/shadowbench/\n")
	}

	fmt.Printf("\n[selftest] %d 项需要处理\n", fail)
	if fail > 0 {
		return 1
	}
	return 0
}

func main() {
	if len(os.Args) < 2 {
		fmt.Fprintf(os.Stderr, "usage: sbench serve|run ...\n")
		os.Exit(2)
	}
	switch os.Args[1] {
	case "serve":
		os.Exit(serve(os.Args[2:]))
	case "run":
		os.Exit(run(os.Args[2:]))
	case "selftest":
		os.Exit(selftest(os.Args[2:]))
	default:
		fmt.Fprintf(os.Stderr, "sbench: unknown subcommand %q\n", os.Args[1])
		os.Exit(2)
	}
}
