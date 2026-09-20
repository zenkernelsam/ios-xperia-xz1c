package main

import (
	"bytes"
	"flag"
	"fmt"
	"io"
	"log"
	"net"
	"os"

	"shadowcore/internal/backend"
	"shadowcore/internal/config"
	"shadowcore/internal/inbound"
)

func main() {
	var (
		cfgPath = flag.String("config", "", "path to config.json")
		genCfg  = flag.Bool("gen-config", false, "write a sample config.json and exit")
		ver     = flag.Bool("version", false, "print version and exit")
	)
	flag.Parse()

	if *ver {
		fmt.Println("ShadowCore 0.1.0 (learning kernel)")
		return
	}
	if *genCfg {
		sample := `{
  "inbounds": [{"type":"mixed","listen":"127.0.0.1","port":1080}],
  "servers": [
    {"type":"direct"},
    {"type":"Shadowsocks","host":"1.2.3.4","port":8388,"password":"pwd","method":"aes-256-gcm"},
    {"type":"Trojan","host":"1.2.3.4","port":443,"password":"pwd"}
  ]
}`
		path := "config.json"
		if *cfgPath != "" {
			path = *cfgPath
		}
		if err := os.WriteFile(path, []byte(sample), 0o644); err != nil {
			log.Fatal(err)
		}
		fmt.Println("wrote", path)
		return
	}

	var cfg *config.Config
	var err error
	if *cfgPath != "" {
		if cfg, err = config.Load(*cfgPath); err != nil {
			log.Fatal(err)
		}
	} else {
		cfg = &config.Config{
			Inbounds: []config.Inbound{{Type: "mixed", Listen: "127.0.0.1", Port: 1080}},
			Servers:  []config.Server{{Type: "direct"}},
		}
	}

	if len(cfg.Servers) == 0 {
		cfg.Servers = []config.Server{{Type: "direct"}}
	}
	srv := cfg.Servers[0]
	b, err := backend.New(backend.Server{
		Type: srv.Type, Host: srv.Host, Port: srv.Port,
		Password: srv.Password, Method: srv.Method, User: srv.User,
	})
	if err != nil {
		log.Fatalf("backend: %v", err)
	}

	for _, in := range cfg.Inbounds {
		addr := net.JoinHostPort(in.Listen, fmt.Sprint(in.Port))
		ln, err := net.Listen("tcp", addr)
		if err != nil {
			log.Fatalf("listen %s: %v", addr, err)
		}
		log.Printf("ShadowCore %s inbound on %s -> backend %s", in.Type, addr, b.Name())
		handler := inbound.Socks5Handler
		if in.Type == "http" {
			handler = inbound.HTTPConnectHandler
		} else if in.Type == "mixed" {
			handler = mixed
		}
		go inbound.Serve(ln, b, handler)
	}
	select {}
}

// mixed sniffs the first byte: 0x05 => SOCKS5, otherwise HTTP.
func mixed(c net.Conn) (string, error) {
	// Peek via a tiny pre-read; we wrap back.
	var b [1]byte
	if _, err := io.ReadFull(c, b[:]); err != nil {
		return "", err
	}
	wrapped := &peekConn{Conn: c, pre: bytes.NewReader(b[:])}
	if b[0] == 0x05 {
		return inbound.Socks5Handler(wrapped)
	}
	return inbound.HTTPConnectHandler(wrapped)
}

type peekConn struct {
	net.Conn
	pre *bytes.Reader
}

func (p *peekConn) Read(b []byte) (int, error) {
	if p.pre.Len() > 0 {
		return p.pre.Read(b)
	}
	return p.Conn.Read(b)
}
