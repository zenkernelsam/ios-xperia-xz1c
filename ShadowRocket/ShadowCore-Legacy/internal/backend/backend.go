package backend

import (
	"fmt"
	"net"
	"sync"
)

// Server is the outbound node description (subset of DLWServer).
type Server struct {
	Type     string
	Host     string
	Port     int
	Password string
	Method   string
	User     string
}

// Backend dials the target through a proxy protocol and returns a stream.
// It is the ShadowCore equivalent of the DLWBackend contract
// (connect/handshake/read/write collapsed into a net.Conn).
type Backend interface {
	Name() string
	Dial(target string) (net.Conn, error)
}

// Factory builds a Backend from a Server.
type Factory func(Server) (Backend, error)

var (
	mu       sync.RWMutex
	registry = map[string]Factory{}
)

// Register adds a backend factory under a type name (the shadow of
// +[DLWBackend initialize]'s type->class dictionary).
func Register(name string, f Factory) {
	mu.Lock()
	defer mu.Unlock()
	registry[name] = f
}

// New looks up and builds a backend for the given server type.
func New(s Server) (Backend, error) {
	mu.RLock()
	f, ok := registry[s.Type]
	mu.RUnlock()
	if !ok {
		return nil, fmt.Errorf("backend type %q is not supported", s.Type)
	}
	return f(s)
}

// Dial is the one-shot convenience used by inbounds.
func Dial(s Server, target string) (net.Conn, error) {
	b, err := New(s)
	if err != nil {
		return nil, err
	}
	return b.Dial(target)
}
