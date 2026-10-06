module shadowbench

go 1.27

// sbench 只需要一个外部依赖: chacha20-ietf-poly1305 要用来给 SS 服务端做第二套 cipher
// (Go 标准库没有 chacha20poly1305)。它已在模块缓存里; go.sum 由 go mod tidy 生成。
require golang.org/x/crypto v0.54.0

require golang.org/x/sys v0.47.0 // indirect
