#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "dxp480t.h"

namespace {

struct fake_bus_t : i2c_byte_data_transport_t {
    std::vector<std::string> events;
    uint8_t high = 0xa5;
    uint8_t low = 0xb5;
    uint8_t firmware = 0x06;
    int fail_read_reg = -1;
    int fail_write_reg = -1;

    int read_byte_data(uint8_t reg, uint8_t &value) override {
        events.push_back("read:" + std::to_string(reg));
        if (reg == fail_read_reg) return -5;
        switch (reg) {
            case 0x5a: value = high; break;
            case 0x5b: value = low; break;
            case 0x5d: value = firmware; break;
            default: return -22;
        }
        return 0;
    }

    int write_byte_data(uint8_t reg, uint8_t value) override {
        events.push_back("write:" + std::to_string(reg) + ":" + std::to_string(value));
        return reg == fail_write_reg ? -5 : 0;
    }

    void wait_us(unsigned int usec) override {
        events.push_back("wait:" + std::to_string(usec));
    }
};

void expect(bool condition, const char *message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

void test_probe_is_read_only() {
    fake_bus_t bus;
    dxp480t_controller_info_t info;
    std::string error;
    expect(identify_dxp480t_controller(bus, info, error), "known controller should identify");
    expect(info.firmware_version == 0x06, "firmware version should be reported");
    expect(bus.events == std::vector<std::string>{"read:90", "read:91", "wait:1000", "read:93"},
           "probe must read only the three documented identity registers");
}

void test_steady_white_order_and_delays() {
    fake_bus_t bus;
    dxp480t_controller_info_t info;
    std::string error;
    expect(set_dxp480t_power_white(bus, info, error), "known controller should accept plan");
    const std::vector<std::string> expected{
        "read:90", "read:91", "wait:1000", "read:93",
        "write:80:0", "wait:10000",
        "write:81:0", "wait:10000",
        "write:177:2", "wait:2000",
        "write:160:1", "wait:2000",
    };
    expect(bus.events == expected, "four writes and OEM inter-write delays must match exactly");
}

void test_wrong_chip_id_stops_before_writes() {
    fake_bus_t bus;
    bus.high = 0xc5;
    dxp480t_controller_info_t info;
    std::string error;
    expect(!set_dxp480t_power_white(bus, info, error), "wrong ID must be rejected");
    expect(bus.events.size() == 1 && bus.events[0] == "read:90",
           "wrong high ID byte must stop immediately without writes");
}

void test_wrong_low_id_stops_before_version() {
    fake_bus_t bus;
    bus.low = 0xb4;
    dxp480t_controller_info_t info;
    std::string error;
    expect(!set_dxp480t_power_white(bus, info, error), "wrong low ID must be rejected");
    expect(bus.events == std::vector<std::string>{"read:90", "read:91"},
           "wrong low ID byte must stop before firmware read and writes");
}

void test_wrong_firmware_stops_before_writes() {
    fake_bus_t bus;
    bus.firmware = 0x07;
    dxp480t_controller_info_t info;
    std::string error;
    expect(!set_dxp480t_power_white(bus, info, error), "untested firmware must be rejected");
    for (const auto &event : bus.events)
        expect(event.rfind("write:", 0) != 0, "unsupported firmware must cause no writes");
}

void test_read_error_stops_before_writes() {
    fake_bus_t bus;
    bus.fail_read_reg = 0x5b;
    dxp480t_controller_info_t info;
    std::string error;
    expect(!set_dxp480t_power_white(bus, info, error), "read error must be rejected");
    expect(bus.events == std::vector<std::string>{"read:90", "read:91"},
           "read error must halt before version read and writes");
}

void test_write_error_stops_sequence() {
    fake_bus_t bus;
    bus.fail_write_reg = 0xb1;
    dxp480t_controller_info_t info;
    std::string error;
    expect(!set_dxp480t_power_white(bus, info, error), "write error must be reported");
    int writes = 0;
    for (const auto &event : bus.events) {
        if (event.rfind("write:", 0) == 0) ++writes;
    }
    expect(writes == 3, "write error must stop before the fourth write, without retry");
}

} // namespace

int main() {
    test_probe_is_read_only();
    test_steady_white_order_and_delays();
    test_wrong_chip_id_stops_before_writes();
    test_wrong_low_id_stops_before_version();
    test_wrong_firmware_stops_before_writes();
    test_read_error_stops_before_writes();
    test_write_error_stops_sequence();
    std::cout << "DXP480T protocol tests passed\n";
    return 0;
}
