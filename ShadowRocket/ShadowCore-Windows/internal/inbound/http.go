package inbound

import (
	"bufio"
	"fmt"
	"net"
	"strings"
)

// HTTPConnectHandler parses an HTTP request; supports CONNECT host:port.
// (Plain HTTP proxying is intentionally minimal here.)
func HTTPConnectHandler(c net.Conn) (string, error) {
	br := bufio.NewReader(c)
	line, err := br.ReadString('\n')
	if err != nil {
		return "", err
	}
	parts := strings.Fields(strings.TrimSpace(line))
	if len(parts) < 2 {
		return "", fmt.Errorf("bad request line")
	}
	method, target := parts[0], parts[1]
	// drain headers
	for {
		l, err := br.ReadString('\n')
		if err != nil {
			return "", err
		}
		if l == "\r\n" || l == "\n" {
			break
		}
	}
	if strings.EqualFold(method, "CONNECT") {
		if _, err := c.Write([]byte("HTTP/1.1 200 Connection Established\r\n\r\n")); err != nil {
			return "", err
		}
		return target, nil
	}
	return "", fmt.Errorf("only CONNECT supported, got %s", method)
}
