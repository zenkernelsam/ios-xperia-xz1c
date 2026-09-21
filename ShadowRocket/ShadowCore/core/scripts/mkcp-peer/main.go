// mKCP's segment codec, from the peer's own implementation.
//
// This is not a peer over a socket like the other interop programs: it is the *code* of the peer that
// matters here. `crate::mkcp` claims to write v2ray's segment format - `[conv u16 BE][cmd][opt]` and
// everything after it big endian - and the unit tests next to it check that claim against bytes written
// by hand from reading Xray's source, which is the same author reading the same file twice. This
// program hands the same bytes to Xray's own `Serialize` and `ReadSegment` instead.
//
// Usage: it speaks one line at a time on stdin/stdout.
//
//	decode <hex>   -> the segment, as Xray parses it, in a one-line form
//	encode data <conv> <opt> <timestamp> <number> <sendingNext> <hex payload>
//	encode ack  <conv> <opt> <window> <next> <timestamp> <number,number,...>
//	encode cmd  <conv> <cmd> <opt> <sendingNext> <receivingNext> <peerRTO>
//
// Every answer is one line of hex (`ok <hex>`) so the test on the Rust side can compare bytes without a
// second vocabulary in between.
package main

import (
	"bufio"
	"encoding/binary"
	"encoding/hex"
	"fmt"
	"os"
	"strconv"
	"strings"

	"github.com/xtls/xray-core/transport/internet/kcp"
)

func parseUint(s string, bits int) uint64 {
	v, err := strconv.ParseUint(s, 10, bits)
	if err != nil {
		die("not a number: " + s)
	}
	return v
}

func die(why string) {
	fmt.Fprintln(os.Stderr, why)
	os.Exit(1)
}

func main() {
	in := bufio.NewScanner(os.Stdin)
	in.Buffer(make([]byte, 0, 1<<16), 1<<20)
	out := bufio.NewWriter(os.Stdout)
	defer out.Flush()

	for in.Scan() {
		fields := strings.Fields(in.Text())
		if len(fields) == 0 {
			continue
		}
		switch fields[0] {
		case "decode":
			raw, err := hex.DecodeString(fields[1])
			if err != nil {
				die("not hex")
			}
			seg, extra := kcp.ReadSegment(raw)
			if seg == nil {
				fmt.Fprintln(out, "invalid")
				continue
			}
			if len(extra) != 0 {
				fmt.Fprintf(out, "extra %d\n", len(extra))
				continue
			}
			fmt.Fprintf(out, "%s %d %d\n", name(seg), seg.Conversation(), len(raw))
		case "encode":
			seg := build(fields)
			raw := make([]byte, seg.ByteSize())
			seg.Serialize(raw)
			fmt.Fprintf(out, "ok %s\n", hex.EncodeToString(raw))
		default:
			die("unknown verb: " + fields[0])
		}
		out.Flush()
	}
}

func name(seg kcp.Segment) string {
	switch seg.Command() {
	case kcp.CommandData:
		return "data"
	case kcp.CommandACK:
		return "ack"
	default:
		return "cmd"
	}
}

func build(fields []string) kcp.Segment {
	switch fields[1] {
	case "data":
		seg := kcp.NewDataSegment()
		seg.Conv = uint16(parseUint(fields[2], 16))
		seg.Option = kcp.SegmentOption(parseUint(fields[3], 8))
		seg.Timestamp = uint32(parseUint(fields[4], 32))
		seg.Number = uint32(parseUint(fields[5], 32))
		seg.SendingNext = uint32(parseUint(fields[6], 32))
		payload, err := hex.DecodeString(fields[7])
		if err != nil {
			die("the payload is not hex")
		}
		seg.Data().Write(payload)
		return seg
	case "ack":
		seg := kcp.NewAckSegment(128)
		seg.Conv = uint16(parseUint(fields[2], 16))
		seg.Option = kcp.SegmentOption(parseUint(fields[3], 8))
		seg.ReceivingWindow = uint32(parseUint(fields[4], 32))
		seg.ReceivingNext = uint32(parseUint(fields[5], 32))
		seg.Timestamp = uint32(parseUint(fields[6], 32))
		if len(fields) > 7 && fields[7] != "" {
			for _, one := range strings.Split(fields[7], ",") {
				seg.PutNumber(uint32(parseUint(one, 32)))
			}
		}
		return seg
	case "cmd":
		seg := kcp.NewCmdOnlySegment()
		seg.Conv = uint16(parseUint(fields[2], 16))
		seg.Cmd = kcp.Command(parseUint(fields[3], 8))
		seg.Option = kcp.SegmentOption(parseUint(fields[4], 8))
		seg.SendingNext = uint32(parseUint(fields[5], 32))
		seg.ReceivingNext = uint32(parseUint(fields[6], 32))
		seg.PeerRTO = uint32(parseUint(fields[7], 32))
		return seg
	default:
		die("unknown segment: " + fields[1])
	}
	return nil
}

var _ = binary.BigEndian
