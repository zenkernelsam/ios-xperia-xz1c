// MaxMind's own reader, over the engine's own two databases.
//
// `crate::mmdb` claims to read the format the engine's `GEOIP` and `IP-ASN` rules are matched
// against. Its unit tests check that claim against files it builds itself, which is one author
// reading the specification twice. This program reads the two *real* databases - the ones the app
// ships, `GeoLite2-Country.mmdb` and `GeoLite2-ASN.mmdb` - with MaxMind's own Go reader, through
// the same two key paths the engine's `-[MMDB lookupWithSocketAddress:]` and
// `-[MMDB lookupWithSocketAddress:asn:aso:]` read, and answers one line per address, using the
// engine's own strings for a miss (`--` for the country, `0` for the ASN).
//
// Usage: mmdb-peer <directory holding the two .mmdb files>
//
//	addresses arrive on stdin, one per line, and each one answers `<country> <asn>`.
package main

import (
	"bufio"
	"fmt"
	"net"
	"os"
	"path/filepath"
	"strings"

	"github.com/oschwald/maxminddb-golang"
)

// The engine's key path for `GEOIP`: `country.iso_code`, and nothing else - there is no fallback to
// `registered_country` or `represented_country` in the binary.
type countryRecord struct {
	Country struct {
		ISOCode string `maxminddb:"iso_code"`
	} `maxminddb:"country"`
}

// And for `IP-ASN`: `autonomous_system_number`.
type asnRecord struct {
	ASN uint32 `maxminddb:"autonomous_system_number"`
}

func main() {
	if len(os.Args) != 2 {
		fmt.Fprintln(os.Stderr, "usage: mmdb-peer <directory holding GeoLite2-Country.mmdb and GeoLite2-ASN.mmdb>")
		os.Exit(1)
	}
	country, err := maxminddb.Open(filepath.Join(os.Args[1], "GeoLite2-Country.mmdb"))
	if err != nil {
		die(err.Error())
	}
	defer country.Close()
	asn, err := maxminddb.Open(filepath.Join(os.Args[1], "GeoLite2-ASN.mmdb"))
	if err != nil {
		die(err.Error())
	}
	defer asn.Close()

	in := bufio.NewScanner(os.Stdin)
	out := bufio.NewWriter(os.Stdout)
	defer out.Flush()
	for in.Scan() {
		text := strings.TrimSpace(in.Text())
		if text == "" {
			continue
		}
		ip := net.ParseIP(text)
		if ip == nil {
			die("not an address: " + text)
		}
		fmt.Fprintf(out, "%s %d\n", code(country, ip), number(asn, ip))
	}
	if err := in.Err(); err != nil {
		die(err.Error())
	}
}

// The country code, or `--` for a miss - which is what the engine returns from a lookup that found
// nothing, and is deliberately not the empty string (that is what a missing database gives).
func code(db *maxminddb.Reader, ip net.IP) string {
	var record countryRecord
	// A miss is not an error here: the reader leaves the record zero-valued.
	if err := db.Lookup(ip, &record); err != nil {
		return "--"
	}
	if record.Country.ISOCode == "" {
		return "--"
	}
	return record.Country.ISOCode
}

// The autonomous system number, or 0 for a miss.
func number(db *maxminddb.Reader, ip net.IP) uint32 {
	var record asnRecord
	if err := db.Lookup(ip, &record); err != nil {
		return 0
	}
	return record.ASN
}

func die(why string) {
	fmt.Fprintln(os.Stderr, why)
	os.Exit(1)
}
