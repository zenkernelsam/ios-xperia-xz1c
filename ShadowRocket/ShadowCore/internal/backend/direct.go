package backend

import "net"

// direct is the DIRECT outbound (no proxy).
type direct struct{}

func (direct) Name() string { return "direct" }

func (direct) Dial(target string) (net.Conn, error) { return net.Dial("tcp", target) }

func init() {
	Register("direct", func(Server) (Backend, error) { return direct{}, nil })
	// "DIRECT" appears in rules; accept both cases.
	Register("DIRECT", func(Server) (Backend, error) { return direct{}, nil })
}
