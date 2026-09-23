// The mKCP/KCP FEC vectors, printed by the peer's own library.
//
// `crate::mkcp_fec` is this project's implementation of the forward error correction kcp-go (and so
// kcptun, and so the engine's `DLWKcpSession`/`FEC`) puts around KCP. What pins whether it is the
// *same* FEC is a byte vector produced by the library the peer uses, and that is what this prints:
// `klauspost/reedsolomon` is the exact Reed-Solomon encoder kcp-go calls, and the framing around it is
// kcp-go's own `fec.go`:
//
//	| FEC SEQID(4B) | FEC TYPE(2B) | SIZE (2B) | PAYLOAD(SIZE) |
//	                 typeData 0xf1 / typeParity 0xf2
//
// with each shard set = `dataShards` data packets followed by `parityShards` parity packets, seqids
// consecutive, and the codeword that the parity covers being the region from offset 6 to the longest
// packet's length, zero padded.
//
// Nothing here imports kcp-go itself (its encoder is unexported); it calls the same Reed-Solomon
// library kcp-go calls, with the framing read off kcp-go's `fec.go`. Run it with `go run .`.
package main

import (
	"encoding/binary"
	"encoding/hex"
	"fmt"

	"github.com/klauspost/reedsolomon"
)

const (
	fecHeaderSize = 6
	typeData      = 0xf1
	typeParity    = 0xf2
)

func print(label string, packet []byte) {
	fmt.Printf("%s %s\n", label, hex.EncodeToString(packet))
}

func main() {
	const dataShards, parityShards = 4, 2
	payloads := [][]byte{
		[]byte("first segment"),
		[]byte("second"),
		{},
		[]byte("a fourth segment, longer than the others"),
	}

	// The data packets, exactly as kcp-go's encoder seals them: seqid, type, the payload's own
	// length, then the payload.
	packets := make([][]byte, dataShards)
	longest := 0
	for i, payload := range payloads {
		packet := make([]byte, fecHeaderSize+2+len(payload))
		binary.LittleEndian.PutUint32(packet, uint32(i))
		binary.LittleEndian.PutUint16(packet[4:], typeData)
		binary.LittleEndian.PutUint16(packet[6:], uint16(len(payload)))
		copy(packet[8:], payload)
		packets[i] = packet
		if len(packet) > longest {
			longest = len(packet)
		}
	}
	for i, packet := range packets {
		print(fmt.Sprintf("data%d", i), packet)
	}
	fmt.Printf("longest %d\n", longest)

	// The codewords the parity covers: offset 6 to the longest packet, zero padded - kcp-go's
	// `shardCache[k][payloadOffset:maxSize]`.
	shards := make([][]byte, dataShards+parityShards)
	for i := range shards {
		shards[i] = make([]byte, longest-fecHeaderSize)
	}
	for i, packet := range packets {
		copy(shards[i], packet[fecHeaderSize:])
	}

	codec, err := reedsolomon.New(dataShards, parityShards)
	if err != nil {
		panic(err)
	}
	if err := codec.Encode(shards); err != nil {
		panic(err)
	}
	for k := 0; k < parityShards; k++ {
		packet := make([]byte, longest)
		binary.LittleEndian.PutUint32(packet, uint32(dataShards+k))
		binary.LittleEndian.PutUint16(packet[4:], typeParity)
		copy(packet[fecHeaderSize:], shards[dataShards+k])
		print(fmt.Sprintf("parity%d", k), packet)
	}

	// What one parity byte is on its own, so the field arithmetic can be checked without the framing.
	print("parity0-region", shards[dataShards])

	// And the recovery: drop data shard 1 and parity shard 0, and ask the peer's library to rebuild.
	// This is the second thing a decoder has to agree on, and it is the peer's `ReconstructData`.
	shards[1] = nil
	shards[dataShards] = nil
	if err := codec.ReconstructData(shards); err != nil {
		panic(err)
	}
	print("recovered1", shards[1])
}
