package inbound

import (
	"io"
	"log"
	"net"
	"sync"

	"shadowcore/internal/backend"
)

// Serve accepts connections on ln, performs the inbound handshake to learn the
// target, dials it through the given backend, then pipes bytes both ways.
func Serve(ln net.Listener, b backend.Backend, handler func(net.Conn) (string, error)) {
	for {
		c, err := ln.Accept()
		if err != nil {
			return
		}
		go func() {
			defer c.Close()
			target, err := handler(c)
			if err != nil || target == "" {
				return
			}
			remote, err := b.Dial(target)
			if err != nil {
				log.Printf("dial %s via %s failed: %v", target, b.Name(), err)
				return
			}
			defer remote.Close()
			pipe(c, remote)
		}()
	}
}

func pipe(a, b net.Conn) {
	var wg sync.WaitGroup
	wg.Add(2)
	cp := func(dst, src net.Conn) {
		defer wg.Done()
		io.Copy(dst, src)
		if cw, ok := dst.(interface{ CloseWrite() error }); ok {
			_ = cw.CloseWrite()
		} else {
			dst.Close()
		}
	}
	go cp(a, b)
	go cp(b, a)
	wg.Wait()
}
