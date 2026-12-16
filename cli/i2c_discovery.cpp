#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <vector>

#include "i2c.h"

bool find_unique_i801_adapter(const std::string &sysfs_root,
                              i2c_adapter_info_t &adapter,
                              std::string &error) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::is_directory(sysfs_root, ec) || ec) {
        error = "I2C sysfs is unavailable; load the i2c-dev module";
        return false;
    }

    std::vector<i2c_adapter_info_t> matches;
    for (const auto &entry : fs::directory_iterator(sysfs_root, ec)) {
        if (ec) {
            error = "failed to enumerate I2C adapters: " + ec.message();
            return false;
        }

        const std::string bus_name = entry.path().filename().string();
        if (bus_name.rfind("i2c-", 0) != 0) continue;

        std::ifstream name_file(entry.path() / "device/name");
        std::string name;
        if (!name_file || !std::getline(name_file, name)) continue;
        if (name.rfind("SMBus I801", 0) != 0) continue;

        matches.push_back({bus_name, "/dev/" + bus_name, name});
    }

    if (matches.size() != 1) {
        std::ostringstream message;
        message << "expected exactly one SMBus I801 adapter, found " << matches.size();
        error = message.str();
        return false;
    }

    adapter = matches.front();
    return true;
}

bool i2c_address_unclaimed(const std::string &bus_name, uint8_t address,
                           const std::string &sysfs_devices_root,
                           std::string &error) {
    namespace fs = std::filesystem;
    if (bus_name.rfind("i2c-", 0) != 0) {
        error = "invalid I2C bus name";
        return false;
    }
    std::error_code ec;
    if (!fs::is_directory(sysfs_devices_root, ec) || ec) {
        error = "I2C device sysfs is unavailable; refusing access";
        return false;
    }

    std::ostringstream address_name;
    address_name << bus_name.substr(4) << "-" << std::hex << std::nouppercase
                 << std::setw(4) << std::setfill('0') << static_cast<unsigned int>(address);
    const fs::path client = fs::path(sysfs_devices_root) / address_name.str();
    const bool exists = fs::exists(client, ec);
    if (ec) {
        error = "failed to inspect I2C address ownership: " + ec.message();
        return false;
    }
    if (exists) {
        const fs::path driver = client / "driver";
        std::ostringstream address_text;
        address_text << "0x" << std::hex << std::setw(2) << std::setfill('0')
                     << static_cast<unsigned int>(address);
        if (fs::exists(driver, ec)) {
            error = "I2C address " + address_text.str() + " is claimed by a kernel driver";
        } else {
            error = "an I2C client already exists at address " + address_text.str() + "; refusing access";
        }
        return false;
    }
    return true;
}
