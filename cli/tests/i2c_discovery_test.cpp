#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdlib.h>
#include <string>

#include "i2c.h"

namespace {

void expect(bool condition, const char *message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

void write_text(const std::filesystem::path &path, const std::string &text) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path);
    out << text;
    expect(static_cast<bool>(out), "fixture file should be writable");
}

struct temp_fixture_t {
    std::filesystem::path root;

    temp_fixture_t() {
        std::string pattern =
            (std::filesystem::temp_directory_path() / "ugreen-leds-i2c-tests-XXXXXX").string();
        char *created = ::mkdtemp(pattern.data());
        expect(created != nullptr, "unique fixture directory should be created");
        root = created;
    }

    ~temp_fixture_t() {
        std::error_code ec;
        std::filesystem::remove_all(root, ec);
    }
};

void test_unique_i801_prefix_discovery() {
    const temp_fixture_t fixture;
    const auto &root = fixture.root;
    write_text(root / "i2c-2/device/name", "Synopsys DesignWare I2C adapter\n");
    write_text(root / "i2c-7/device/name", "SMBus I801 adapter at efa0\n");

    i2c_adapter_info_t adapter;
    std::string error;
    expect(find_unique_i801_adapter(root.string(), adapter, error), "I801 prefix should match");
    expect(adapter.bus_name == "i2c-7", "bus number must be discovered, not fixed");
    expect(adapter.device_path == "/dev/i2c-7", "device path should follow discovered bus");
}

void test_missing_and_ambiguous_adapters_are_rejected() {
    const temp_fixture_t fixture;
    const auto &root = fixture.root;
    write_text(root / "i2c-1/device/name", "DesignWare adapter\n");
    i2c_adapter_info_t adapter;
    std::string error;
    expect(!find_unique_i801_adapter(root.string(), adapter, error), "missing I801 must fail");

    write_text(root / "i2c-2/device/name", "SMBus I801 adapter A\n");
    write_text(root / "i2c-3/device/name", "SMBus I801 adapter B\n");
    expect(!find_unique_i801_adapter(root.string(), adapter, error), "multiple I801 adapters must fail");
}

void test_address_claim_check_is_fail_closed() {
    const temp_fixture_t fixture;
    const auto &root = fixture.root;
    std::string error;
    expect(i2c_address_unclaimed("i2c-7", 0x26, root.string(), error),
           "missing client node means no kernel client is registered");
    std::filesystem::create_directories(root / "7-0026");
    expect(!i2c_address_unclaimed("i2c-7", 0x26, root.string(), error),
           "any existing client node must be refused");
}

} // namespace

int main() {
    test_unique_i801_prefix_discovery();
    test_missing_and_ambiguous_adapters_are_rejected();
    test_address_claim_check_is_fail_closed();
    std::cout << "I2C discovery tests passed\n";
    return 0;
}
