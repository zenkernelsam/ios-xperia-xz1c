package socks

import (
	"encoding/binary"
	"net"
	"strconv"
)

// EncodeAddr encodes "host:port" into the SOCKS5 address form used by SS/Trojan:
//
//	ATYP=1 IPv4: [1][4 bytes][2-byte BE port]
//	ATYP=3 domain: [3][len][bytes][2-byte BE port]
//	ATYP=4 IPv6: [4][16 bytes][2-byte BE port]
func EncodeAddr(target string) ([]byte, error) {
	host, portStr, err := net.SplitHostPort(target)
	if err != nil {
		return nil, err
	}
	port, err := strconv.Atoi(portStr)
	if err != nil {
		return nil, err
	}
	buf := make([]byte, 0, 1+len(host)+3)
	if ip := net.ParseIP(host); ip != nil {
		if v4 := ip.To4(); v4 != nil {
			buf = append(buf, 1)
			buf = append(buf, v4...)
		} else {
			buf = append(buf, 4)
			buf = append(buf, ip.To16()...)
		}
	} else {
		buf = append(buf, 3, byte(len(host)))
		buf = append(buf, host...)
	}
	buf = binary.BigEndian.AppendUint16(buf, uint16(port))
	return buf, nil
}
