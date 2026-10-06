# macos-agent — builds with plain swiftc (no xcodebuild needed; works with
# Command Line Tools). Produces:
#   build/benchagent                                  — agent CLI (unsigned)
#   build/BenchTunnel.appex                           — provider bundle
#   build/BenchAgent.app                              — host app embedding the appex
# Signing is a separate step (make sign IDENTITY="Apple Development: ...")
# because restricted NE entitlements require a provisioning profile.
# CPU cap: swiftc jobs limited via -j (see JOBS).

SWIFTC    ?= swiftc
JOBS      ?= 5            # ~70% of 8 cores
SDK       := $(shell xcrun --show-sdk-path 2>/dev/null)
BUILD     := build
SRC       := Sources

BUNDLE_ID_APP    ?= com.ciscohe.bench.PacketTunnel
BUNDLE_ID_APPEX  ?= com.ciscohe.bench.PacketTunnel.BenchTunnel

AGENT_SRCS  := $(wildcard $(SRC)/BenchAgent/*.swift) \
               $(wildcard $(SRC)/PacketEngine/*.swift)
APPEX_SRCS  := $(wildcard $(SRC)/BenchTunnel/*.swift) \
               $(wildcard $(SRC)/PacketEngine/*.swift)
CSHIM       := $(SRC)/CShim/procinfo.c

RELAY_SRCS  := $(wildcard $(SRC)/BenchRelay/*.swift) \
               $(wildcard $(SRC)/PacketEngine/*.swift)

.PHONY: all agent appex app relay sign clean

all: agent appex app relay

$(BUILD)/CShim.o: $(CSHIM) $(SRC)/CShim/procinfo.h
	@mkdir -p $(BUILD)
	clang -O2 -arch arm64 -c $(CSHIM) -o $@

agent: $(BUILD)/benchagent
$(BUILD)/benchagent: $(AGENT_SRCS) $(BUILD)/CShim.o
	@mkdir -p $(BUILD)
	$(SWIFTC) -O -j $(JOBS) -sdk $(SDK) \
	  -import-objc-header $(SRC)/BenchAgent/bridge.h \
	  -module-name BenchAgent \
	  $(AGENT_SRCS) $(BUILD)/CShim.o \
	  -framework NetworkExtension -framework Foundation -framework CryptoKit \
	  -o $@
	codesign -s - $@          # adhoc: runs locally, carries no restricted entitlements

relay: $(BUILD)/benchrelay
$(BUILD)/benchrelay: $(RELAY_SRCS) $(BUILD)/CShim.o
	@mkdir -p $(BUILD)
	$(SWIFTC) -O -j $(JOBS) -sdk $(SDK) \
	  -import-objc-header $(SRC)/BenchAgent/bridge.h \
	  -module-name BenchRelay \
	  $(RELAY_SRCS) $(BUILD)/CShim.o \
	  -framework Foundation \
	  -o $@
	codesign -s - $@          # adhoc: needs no entitlements; must run as root

appex: $(BUILD)/BenchTunnel.appex
$(BUILD)/BenchTunnel.appex: $(APPEX_SRCS)
	@mkdir -p $(BUILD)
	$(SWIFTC) -O -j $(JOBS) -sdk $(SDK) \
	  -module-name BenchTunnel \
	  $(APPEX_SRCS) \
	  -framework NetworkExtension -framework Foundation \
	  -o $(BUILD)/BenchTunnel.bin
	mkdir -p $@/Contents/MacOS
	cp $(BUILD)/BenchTunnel.bin $@/Contents/MacOS/BenchTunnel
	cp plists/BenchTunnel-Info.plist $@/Contents/Info.plist
	# unsigned: `make sign` applies the developer identity + entitlements

app: $(BUILD)/BenchAgent.app
$(BUILD)/BenchAgent.app: $(BUILD)/benchagent $(BUILD)/BenchTunnel.appex
	mkdir -p $@/Contents/MacOS $@/Contents/PlugIns
	cp $(BUILD)/benchagent $@/Contents/MacOS/
	cp -R $(BUILD)/BenchTunnel.appex $@/Contents/PlugIns/
	cp plists/BenchAgent-Info.plist $@/Contents/Info.plist

# Signing requires an Apple Development identity + matching provisioning
# profile covering the networkextension + vpn.api entitlements.
# Usage: make sign IDENTITY="Apple Development: you@x.com (TEAMID)"
sign:
	@test -n "$(IDENTITY)" || { echo "IDENTITY required"; exit 64; }
	codesign -f -s "$(IDENTITY)" --entitlements entitlements/appex.plist \
	  $(BUILD)/BenchAgent.app/Contents/PlugIns/BenchTunnel.appex
	codesign -f -s "$(IDENTITY)" --entitlements entitlements/app.plist \
	  $(BUILD)/BenchAgent.app
	codesign -v --strict $(BUILD)/BenchAgent.app

clean:
	rm -rf $(BUILD)
