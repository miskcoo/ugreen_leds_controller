#include <array>
#include <sstream>

#include "dxp480t.h"

namespace {

constexpr uint8_t kChipIdHighRegister = 0x5a;
constexpr uint8_t kChipIdLowRegister = 0x5b;
constexpr uint8_t kFirmwareRegister = 0x5d;
constexpr uint8_t kValidatedFirmwareVersion = 0x06;

struct register_write_t {
    uint8_t reg;
    uint8_t value;
    unsigned int delay_after_us;
};

constexpr std::array<register_write_t, 4> kSteadyWhiteWrites{{
    {0x50, 0x00, 10000},
    {0x51, 0x00, 10000},
    {0xb1, 0x02, 2000},
    {0xa0, 0x01, 2000},
}};

std::string byte_hex(uint8_t value) {
    std::ostringstream text;
    text << "0x" << std::hex << std::nouppercase << static_cast<unsigned int>(value);
    return text.str();
}

bool read_register(i2c_byte_data_transport_t &bus, uint8_t reg,
                   uint8_t &value, std::string &error) {
    const int rc = bus.read_byte_data(reg, value);
    if (rc == 0) return true;

    std::ostringstream message;
    message << "failed to read register " << byte_hex(reg) << " (error " << rc << ")";
    error = message.str();
    return false;
}

} // namespace

bool identify_dxp480t_controller(i2c_byte_data_transport_t &bus,
                                  dxp480t_controller_info_t &info,
                                  std::string &error) {
    uint8_t high = 0;
    uint8_t low = 0;
    if (!read_register(bus, kChipIdHighRegister, high, error)) return false;
    if (high != 0xa5) {
        error = "unexpected high controller ID byte " + byte_hex(high) + "; expected 0xa5";
        return false;
    }
    if (!read_register(bus, kChipIdLowRegister, low, error)) return false;
    if (low != 0xb5) {
        error = "unexpected low controller ID byte " + byte_hex(low) + "; expected 0xb5";
        return false;
    }

    bus.wait_us(1000);
    if (!read_register(bus, kFirmwareRegister, info.firmware_version, error)) return false;
    if (info.firmware_version != kValidatedFirmwareVersion) {
        std::ostringstream message;
        message << "unsupported DXP480T Plus LED firmware "
                << byte_hex(info.firmware_version) << "; validated version is 0x06";
        error = message.str();
        return false;
    }
    return true;
}

bool set_dxp480t_power_white(i2c_byte_data_transport_t &bus,
                              dxp480t_controller_info_t &info,
                              std::string &error) {
    if (!identify_dxp480t_controller(bus, info, error)) return false;

    for (const auto &write : kSteadyWhiteWrites) {
        const int rc = bus.write_byte_data(write.reg, write.value);
        if (rc != 0) {
            std::ostringstream message;
            message << "failed writing " << byte_hex(write.value) << " to register "
                    << byte_hex(write.reg) << " (error " << rc
                    << "); sequence halted without retry";
            error = message.str();
            return false;
        }
        bus.wait_us(write.delay_after_us);
    }
    return true;
}
