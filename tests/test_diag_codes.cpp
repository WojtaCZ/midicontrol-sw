#include <string>
#include <vector>

#include "midicontrol/diag_codes.hpp"
#include "midicontrol/protocol/diag.hpp"
#include "test_framework.hpp"

using namespace mc::diag;
namespace pd = mc::protocol::diag;

namespace {
std::vector<uint8_t> resp(uint16_t boot, uint16_t next, const std::vector<pd::Record>& recs) {
    std::vector<uint8_t> v = {uint8_t(boot), uint8_t(boot >> 8), uint8_t(next), uint8_t(next >> 8), uint8_t(recs.size())};
    for (const auto& r : recs) {
        uint8_t b[pd::RECORD_SIZE];
        pd::encodeRecord(r, b);
        v.insert(v.end(), b, b + sizeof b);
    }
    return v;
}
}  // namespace

TEST(diagcodes_text) {
    CHECK_EQ(diagCodeText(13, 3412), std::string("low battery 3412 mV"));
    CHECK_EQ(diagCodeText(1, 0x14), std::string("boot, reset: PIN|SOFTWARE"));
    CHECK_EQ(diagCodeText(1, 0), std::string("boot"));
    CHECK_EQ(diagCodeText(0x7F, 0), std::string("code 0x7F"));
    CHECK_EQ(diagCodeText(16, 4), std::string("4 records lost"));
    CHECK_EQ(diagCodeText(19, 1), std::string("update applied, staging flag not cleared"));
    CHECK_EQ(diagCodeText(17, 0), std::string("ble module reboot"));
    CHECK_EQ(diagCodeText(17, 5000), std::string("ble module reboot, 5000 ms since the last"));
    CHECK_EQ(diagCodeText(18, 0xC4), std::string("ble link lost (supervision timeout), rssi -60 dBm"));
    CHECK_EQ(diagCodeText(18, 0x80), std::string("ble link lost (supervision timeout), rssi unknown"));
}

TEST(diagresp_three_records_with_unknown_code) {
    auto v = resp(7, 3, {{0, 6, 3, 100, 0}, {1, 0x7F, 2, 200, 0}, {2, 13, 2, 300, 3412}});
    auto d = decodeDiagResp(v.data(), v.size(), 1'000'000);
    CHECK(d.has_value());
    CHECK_EQ(d->bootId, uint16_t(7));
    CHECK_EQ(d->nextCursor, uint16_t(3));
    CHECK_EQ(d->entries.size(), size_t(3));
    CHECK_EQ(d->entries[0].node, std::string("remote"));
    CHECK_EQ(d->entries[0].level, 'I');
    CHECK_EQ(d->entries[0].uptimeMs, uint64_t(100));
    CHECK_EQ(d->entries[0].boot, uint32_t(7));
    CHECK_EQ(d->entries[0].pcTimeMs, int64_t(1'000'000));
    CHECK_EQ(d->entries[1].text, std::string("code 0x7F"));
    CHECK_EQ(d->entries[1].level, 'W');
    CHECK_EQ(d->entries[2].text, std::string("low battery 3412 mV"));
    CHECK_EQ(d->entries[2].tag, std::string("diag"));
}

TEST(diagresp_fault_detail_folded) {
    auto v = resp(2, 5, {{0, 2, 1, 900, 1},  // FAULT, kind 1 = HARDFAULT
                         {1, 3, 1, 900, 0x08001234}, {2, 3, 1, 900, 0x08005678}, {3, 3, 1, 900, 0x61000000}, {4, 3, 1, 900, 3}});
    auto d = decodeDiagResp(v.data(), v.size(), 5);
    CHECK(d.has_value());
    CHECK_EQ(d->entries.size(), size_t(1));
    const auto& e = d->entries[0];
    CHECK_EQ(e.level, 'E');
    CHECK(e.fault.has_value());
    CHECK_EQ(e.fault->kind, std::string("HARDFAULT"));
    CHECK_EQ(e.fault->pc, uint32_t(0x08001234));
    CHECK_EQ(e.fault->lr, uint32_t(0x08005678));
    CHECK_EQ(e.fault->xpsr, uint32_t(0x61000000));
}

// Bench 8.7 (2026-12-06): the remote's forced NMI / stack overflow arrive as FAULT kind 7 / 8, not UNKNOWN.
TEST(diagresp_fault_kind_nmi_and_stack_overflow) {
    for (auto [arg, name] : {std::pair<uint32_t, const char*>{7, "NMI"}, {8, "STACK_OVERFLOW"}}) {
        auto v = resp(2, 5, {{0, 2, 1, 900, arg},
                             {1, 3, 1, 900, 0x0800a72c}, {2, 3, 1, 900, 0x08005678}, {3, 3, 1, 900, 0x61000000}, {4, 3, 1, 900, 3}});
        auto d = decodeDiagResp(v.data(), v.size(), 5);
        CHECK(d.has_value());
        CHECK_EQ(d->entries.size(), size_t(1));
        CHECK(d->entries[0].fault.has_value());
        CHECK_EQ(d->entries[0].fault->kind, std::string(name));
    }
}

// The remote's recordFatal(LOOP_STALL): LOOP_STALL(pc) + 4 x FAULT_DETAIL (pc, lr, xpsr, ipsr), all level ERROR (1).
TEST(diagresp_loop_stall_is_a_fault_with_details) {
    auto v = resp(9, 6, {{0, 1, 3, 10, 0x08},  // BOOT
                         {1, 4, 1, 5000, 0x08002468},  // LOOP_STALL, arg = pc
                         {2, 3, 1, 5000, 0x08002468}, {3, 3, 1, 5000, 0x0800ABCD}, {4, 3, 1, 5000, 0x21000000}, {5, 3, 1, 5000, 15}});
    auto d = decodeDiagResp(v.data(), v.size(), 5);
    CHECK(d.has_value());
    CHECK_EQ(d->entries.size(), size_t(2));
    const auto& e = d->entries[1];
    CHECK_EQ(e.level, 'E');
    CHECK_EQ(e.text, std::string("loop stall, pc 0x08002468"));
    CHECK(e.fault.has_value());
    CHECK_EQ(e.fault->kind, std::string("LOOP_STALL"));
    CHECK_EQ(e.fault->pc, uint32_t(0x08002468));
    CHECK_EQ(e.fault->lr, uint32_t(0x0800ABCD));
    CHECK_EQ(e.fault->xpsr, uint32_t(0x21000000));
    CHECK_EQ(e.fault->uptimeMs, uint64_t(5000));
}

// LOOP_STALL whose details never come (n = 0 next / flush): still a fault, pc from the record's arg
TEST(diagresp_loop_stall_without_details_keeps_pc) {
    auto v = resp(9, 1, {{0, 4, 1, 5000, 0x08002468}});
    auto d = decodeDiagResp(v.data(), v.size(), 5);
    CHECK(d.has_value());
    CHECK_EQ(d->entries.size(), size_t(1));
    CHECK(d->entries[0].fault.has_value());
    CHECK_EQ(d->entries[0].fault->kind, std::string("LOOP_STALL"));
    CHECK_EQ(d->entries[0].fault->pc, uint32_t(0x08002468));
}

TEST(diagresp_rejects_bad_length) {
    auto v = resp(1, 1, {{0, 6, 3, 1, 0}});
    CHECK(!decodeDiagResp(v.data(), v.size() - 1, 0).has_value());
    CHECK(!decodeDiagResp(v.data(), 3, 0).has_value());
    auto z = resp(1, 1, {});
    auto d = decodeDiagResp(z.data(), z.size(), 0);
    CHECK(d.has_value());
    CHECK(d->entries.empty());
}

TEST(diagresp_truncated_fault_detail_still_yields_entry) {
    auto v = resp(2, 2, {{0, 2, 1, 900, 2}, {1, 3, 1, 900, 0x1111}});
    auto d = decodeDiagResp(v.data(), v.size(), 5);
    CHECK(d.has_value());
    CHECK_EQ(d->entries.size(), size_t(1));
    CHECK_EQ(d->entries[0].fault->kind, std::string("MEMMANAGE"));
    CHECK_EQ(d->entries[0].fault->pc, uint32_t(0x1111));
}

TEST(diagcodes_boot_all_cause_bits) {
    // arg = (RCC_CSR >> 24) & 0xFE: bit1 OBL, 2 PIN, 3 POWER, 4 SOFTWARE, 5 IWDG, 6 WWDG, 7 LOWPOWER
    CHECK_EQ(diagCodeText(1, 0xFE), std::string("boot, reset: OBL|PIN|POWER|SOFTWARE|IWDG|WWDG|LOWPOWER"));
    CHECK_EQ(diagCodeText(1, 0x20), std::string("boot, reset: IWDG"));
}

TEST(diagresp_fault_split_across_responses) {
    DiagRespDecoder dec;
    // FAULT + 2 details in the first page (last slots), 2 details in the next
    auto a = resp(2, 3, {{0, 6, 3, 10, 0}, {1, 2, 1, 900, 1}, {2, 3, 1, 900, 0x08001234}});
    auto b = resp(2, 6, {{3, 3, 1, 900, 0x08005678}, {4, 3, 1, 900, 0x61000000}, {5, 3, 1, 900, 3}, {6, 6, 3, 950, 0}});
    auto d1 = dec.decode(a.data(), a.size(), 1);
    CHECK(d1.has_value());
    CHECK_EQ(d1->entries.size(), size_t(1));  // the incomplete FAULT is held back
    auto d2 = dec.decode(b.data(), b.size(), 2);
    CHECK(d2.has_value());
    CHECK_EQ(d2->entries.size(), size_t(2));
    CHECK(d2->entries[0].fault.has_value());
    CHECK_EQ(d2->entries[0].fault->pc, uint32_t(0x08001234));
    CHECK_EQ(d2->entries[0].fault->lr, uint32_t(0x08005678));
    CHECK_EQ(d2->entries[0].fault->xpsr, uint32_t(0x61000000));
    CHECK_EQ(d2->entries[1].text, std::string("ble connected"));
}

TEST(diagresp_boot_change_flushes_pending_fault) {
    DiagRespDecoder dec;
    auto a = resp(2, 2, {{0, 2, 1, 900, 1}, {1, 3, 1, 900, 0x1111}});
    auto b = resp(3, 1, {{0, 6, 3, 5, 0}});
    CHECK_EQ(dec.decode(a.data(), a.size(), 1)->entries.size(), size_t(0));
    auto d = dec.decode(b.data(), b.size(), 2);
    CHECK_EQ(d->entries.size(), size_t(2));
    CHECK(d->entries[0].fault.has_value());
    CHECK_EQ(d->entries[0].boot, uint32_t(2));
    CHECK_EQ(d->entries[0].fault->pc, uint32_t(0x1111));
    CHECK_EQ(d->entries[1].boot, uint32_t(3));
}
