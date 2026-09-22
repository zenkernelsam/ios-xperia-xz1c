package inbound

import (
	"encoding/binary"
	"fmt"
	"io"
	"net"
)

// Socks5Handler implements the SOCKS5 CONNECT handshake and returns "host:port".
func Socks5Handler(c net.Conn) (string, error) {
	br := make([]byte, 2)
	if _, err := io.ReadFull(c, br); err != nil {
		return "", err
	}
	if br[0] != 0x05 {
		return "", fmt.Errorf("not socks5")
	}
	methods := make([]byte, int(br[1]))
	if _, err := io.ReadFull(c, methods); err != nil {
		return "", err
	}
	if _, err := c.Write([]byte{0x05, 0x00}); err != nil { // no-auth
		return "", err
	}
	req := make([]byte, 4)
	if _, err := io.ReadFull(c, req); err != nil {
		return "", err
	}
	if req[0] != 0x05 || req[1] != 0x01 { // only CONNECT
		c.Write([]byte{0x05, 0x07, 0x00, 0x01, 0, 0, 0, 0, 0, 0})
		return "", fmt.Errorf("unsupported cmd %d", req[1])
	}
	host, err := readHost(c, req[3])
	if err != nil {
		return "", err
	}
	pb := make([]byte, 2)
	if _, err := io.ReadFull(c, pb); err != nil {
		return "", err
	}
	port := binary.BigEndian.Uint16(pb)
	// success reply (bound addr 0.0.0.0:0)
	c.Write([]byte{0x05, 0x00, 0x00, 0x01, 0, 0, 0, 0, 0, 0})
	return net.JoinHostPort(host, fmt.Sprint(port)), nil
}

func readHost(c net.Conn, atyp byte) (string, error) {
	switch atyp {
	case 0x01:
		b := make([]byte, 4)
		_, err := io.ReadFull(c, b)
		return net.IP(b).String(), err
	case 0x03:
		l := make([]byte, 1)
		if _, err := io.ReadFull(c, l); err != nil {
			return "", err
		}
		b := make([]byte, int(l[0]))
		_, err := io.ReadFull(c, b)
		return string(b), err
	case 0x04:
		b := make([]byte, 16)
		_, err := io.ReadFull(c, b)
		return net.IP(b).String(), err
	}
	return "", fmt.Errorf("bad atyp %d", atyp)
}
