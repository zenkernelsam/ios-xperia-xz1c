
#include "LibraryArchive.h"
#include "FunctionConstants.h"
#include "MetalDeviceCapabilities.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

static int g_checks = 0;
#define CHECK(cond) do { assert(cond); ++g_checks; } while (0)

static void push_le(std::vector<uint8_t> &buf, uint64_t val, unsigned n) {
    for (unsigned i = 0; i < n; ++i) buf.push_back(static_cast<uint8_t>((val >> (8 * i)) & 0xffu));
}

struct MockFunc {
    std::string name;
    uint8_t type;
    std::vector<uint8_t> air;
    std::array<uint8_t, 32> hash;
};

static std::vector<uint8_t> build_mtlb_v2(const std::vector<MockFunc> &funcs, size_t pad_air_bytes = 0) {
    std::vector<uint8_t> fn_sec;
    push_le(fn_sec, funcs.size(), 4);
    std::vector<uint8_t> air_sec;
    for (const auto &f : funcs) {
        uint64_t air_off = air_sec.size();
        air_sec.insert(air_sec.end(), f.air.begin(), f.air.end());
        std::vector<uint8_t> grp;
        grp.insert(grp.end(), {'N','A','M','E'});
        push_le(grp, f.name.size() + 1, 2);
        grp.insert(grp.end(), f.name.begin(), f.name.end());
        grp.push_back(0);
        grp.insert(grp.end(), {'T','Y','P','E'});
        push_le(grp, 1, 2);
        grp.push_back(f.type);
        grp.insert(grp.end(), {'O','F','F','T'});
        push_le(grp, 24, 2);
        push_le(grp, 0, 8);
        push_le(grp, 0, 8);
        push_le(grp, air_off, 8);
        grp.insert(grp.end(), {'H','A','S','H'});
        push_le(grp, 32, 2);
        grp.insert(grp.end(), f.hash.begin(), f.hash.end());
        grp.insert(grp.end(), {'M','D','S','Z'});
        push_le(grp, 8, 2);
        push_le(grp, f.air.size(), 8);
        grp.insert(grp.end(), {'E','N','D','T'});

        push_le(fn_sec, grp.size() + 4, 4);
        fn_sec.insert(fn_sec.end(), grp.begin(), grp.end());
    }
    if (pad_air_bytes > air_sec.size()) air_sec.resize(pad_air_bytes, 0xA5);

    uint64_t s0_start = 88;
    uint64_t s0_size = fn_sec.size() - 4;
    uint64_t s1_start = s0_start + fn_sec.size();
    uint64_t s1_size = 16;
    uint64_t s2_start = s1_start + s1_size;
    uint64_t s2_size = 16;
    uint64_t s3_start = s2_start + s2_size;
    uint64_t s3_size = air_sec.size();
    uint64_t total = s3_start + s3_size;

    std::vector<uint8_t> out;
    out.reserve(total);
    out.insert(out.end(), {'M','T','L','B'});
    push_le(out, 1, 2);
    push_le(out, 2, 2);
    push_le(out, 0, 8);
    push_le(out, total, 8);
    push_le(out, s0_start, 8); push_le(out, s0_size, 8);
    push_le(out, s1_start, 8); push_le(out, s1_size, 8);
    push_le(out, s2_start, 8); push_le(out, s2_size, 8);
    push_le(out, s3_start, 8); push_le(out, s3_size, 8);
    CHECK(out.size() == 88);
    out.insert(out.end(), fn_sec.begin(), fn_sec.end());
    out.resize(s1_start + s1_size, 0);
    out.resize(s2_start + s2_size, 0);
    out.insert(out.end(), air_sec.begin(), air_sec.end());
    CHECK(out.size() == total);
    return out;
}

int main() {
    using namespace GPU::Compiler;

    // 1. Verify raised MPS-compatible limits
    CHECK(LibraryArchive::MaxBytes == 64u * 1024u * 1024u);
    CHECK(LibraryArchive::MaxFunctionCount == 16384u);

    // 2. Load real extracted D8F18H.air.bc (9120 B) from iOS 16.7.16 MPSImage.framework
    std::ifstream ifs("/mnt/d/Desktop/Git/ios-xperia-xz1c/build/springboard-stage3-mps-d8f18h-fix-20261208/D8F18H.air.bc", std::ios::binary);
    CHECK(ifs.good());
    std::vector<uint8_t> d8_air((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    CHECK(d8_air.size() == 9120u);
    CHECK(d8_air[0] == 0xde && d8_air[1] == 0xc0 && d8_air[2] == 0x17 && d8_air[3] == 0x0b);

    // 3. Simulate MPSCore-scale MTLB: 4117 functions (4063 TYPE=4 helper + 53 TYPE=2 kernels + D8F18H), >16MiB total!
    std::vector<MockFunc> mps_funcs;
    mps_funcs.reserve(4117);
    std::array<uint8_t, 32> h0{}; h0[0] = 0x42;
    for (int i = 0; i < 4063; ++i) {
        mps_funcs.push_back({"mps_helper_" + std::to_string(i), 4u, {0xde, 0xc0, 0x17, 0x0b, 1, 2, 3, 4}, h0});
    }
    for (int i = 0; i < 53; ++i) {
        mps_funcs.push_back({"mps_kern_" + std::to_string(i), 2u, {0xde, 0xc0, 0x17, 0x0b, 5, 6, 7, 8}, h0});
    }
    std::array<uint8_t, 32> d8_hash{}; d8_hash[0] = 0xD8; d8_hash[31] = 0x18;
    mps_funcs.push_back({"D8F18H", 2u, d8_air, d8_hash});
    CHECK(mps_funcs.size() == 4117u);

    std::vector<uint8_t> big_mtlb = build_mtlb_v2(mps_funcs, 20u * 1024u * 1024u);
    CHECK(big_mtlb.size() > 16u * 1024u * 1024u);
    CHECK(big_mtlb.size() < LibraryArchive::MaxBytes);
    CHECK(LibraryArchive::container(big_mtlb.data(), big_mtlb.size()));

    std::vector<LibraryArchive::Function> parsed;
    std::string err;
    CHECK(LibraryArchive::parse(big_mtlb.data(), big_mtlb.size(), parsed, err));
    CHECK(err.empty());
    CHECK(parsed.size() == 4117u);

    bool found_d8 = false;
    size_t type4_cnt = 0, type2_cnt = 0;
    for (const auto &r : parsed) {
        if (r.type == 4u) ++type4_cnt;
        if (r.type == 2u) ++type2_cnt;
        if (r.name == "D8F18H") {
            found_d8 = true;
            CHECK(r.type == 2u);
            CHECK(r.size == 9120u);
            CHECK(r.hash == d8_hash);
            CHECK(r.offset + r.size <= big_mtlb.size());
            CHECK(std::memcmp(big_mtlb.data() + r.offset, d8_air.data(), d8_air.size()) == 0);
        }
    }
    CHECK(found_d8);
    CHECK(type4_cnt == 4063u);
    CHECK(type2_cnt == 54u);

    // 4. Verify D8F18H function constant resolution contract (kUseSoftwareLinearFilter: bool, index 0, required=true)
    std::vector<FunctionConstant> decls = {
        {"kUseSoftwareLinearFilter", 0u, constantType("bool"), true},
    };
    CHECK(decls[0].type == 53u);
    CHECK(constantBytes(decls[0].type) == 1u);

    std::vector<FunctionConstantValue> missing_in, resolved;
    CHECK(!resolveFunctionConstants(decls, missing_in, resolved, err));
    CHECK(err.find("kUseSoftwareLinearFilter") != std::string::npos);

    FunctionConstantValue fc_val;
    fc_val.index = 0u;
    fc_val.type = 53u;
    fc_val.bytes[0] = 1u;
    std::vector<FunctionConstantValue> ok_in = {fc_val};
    CHECK(resolveFunctionConstants(decls, ok_in, resolved, err));
    CHECK(resolved.size() == 1u);
    CHECK(resolved[0].index == 0u && resolved[0].type == 53u && resolved[0].bytes[0] == 1u);

    // 5. Negative boundary: >64 MiB rejected cleanly
    CHECK(!LibraryArchive::parse(big_mtlb.data(), LibraryArchive::MaxBytes + 1u, parsed, err));
    CHECK(!err.empty());

    std::printf("ALL_TESTS_PASSED checks=%d\n", g_checks);
    return 0;
}
