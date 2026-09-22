package config

import (
	"encoding/json"
	"os"
)

// Server mirrors the subset of DLWServer fields we need for outbound dialing.
type Server struct {
	Type     string `json:"type"`
	Host     string `json:"host"`
	Port     int    `json:"port"`
	Password string `json:"password,omitempty"`
	Method   string `json:"method,omitempty"` // SS cipher, e.g. aes-256-gcm
	User     string `json:"user,omitempty"`
}

// Inbound is a local listener (mixed = socks5 + http connect).
type Inbound struct {
	Type   string `json:"type"` // "mixed" | "socks5" | "http"
	Listen string `json:"listen"`
	Port   int    `json:"port"`
}

type Config struct {
	Inbounds []Inbound `json:"inbounds"`
	Servers  []Server  `json:"servers"`
}

func Load(path string) (*Config, error) {
	b, err := os.ReadFile(path)
	if err != nil {
		return nil, err
	}
	var c Config
	if err := json.Unmarshal(b, &c); err != nil {
		return nil, err
	}
	if len(c.Inbounds) == 0 {
		c.Inbounds = []Inbound{{Type: "mixed", Listen: "127.0.0.1", Port: 1080}}
	}
	return &c, nil
}
