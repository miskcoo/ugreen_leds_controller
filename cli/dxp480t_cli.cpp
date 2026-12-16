#include <iostream>
#include <fstream>
#include <string>

#include "dxp480t.h"
#include "dxp480t_cli.h"

namespace {

constexpr const char *kI2CDevSysfs = "/sys/class/i2c-dev";
constexpr const char *kI2CDevicesSysfs = "/sys/bus/i2c/devices";
constexpr uint16_t kDxp480tAddress = 0x26;

void show_dxp480t_usage() {
    std::cerr << "Usage: ugreen_leds_cli dxp480t <probe|white>\n"
                 "  probe  Read controller ID and firmware; performs no writes\n"
                 "  white  Set the single power LED to steady white\n";
}

} // namespace

int run_dxp480t_cli(int argc, char *argv[]) {
    if (argc != 3 || (std::string(argv[2]) != "probe" && std::string(argv[2]) != "white")) {
        show_dxp480t_usage();
        return 2;
    }

    std::ifstream vendor_file("/sys/class/dmi/id/sys_vendor");
    std::ifstream product_file("/sys/class/dmi/id/product_name");
    std::string vendor;
    std::string product_name;
    if (!vendor_file || !std::getline(vendor_file, vendor) ||
        !product_file || !std::getline(product_file, product_name)) {
        std::cerr << "Err: cannot read system DMI identity; refusing DXP480T access.\n";
        return 1;
    }
    if (vendor != "UGREEN" || product_name != "DXP480T Plus") {
        std::cerr << "Err: this command is restricted to UGREEN DXP480T Plus; found '"
                  << vendor << " / " << product_name << "'.\n";
        return 1;
    }

    i2c_adapter_info_t adapter;
    std::string error;
    if (!find_unique_i801_adapter(kI2CDevSysfs, adapter, error)) {
        std::cerr << "Err: " << error << ". Load i2c-dev if /dev/i2c-* is unavailable.\n";
        return 1;
    }
    if (!i2c_address_unclaimed(adapter.bus_name, kDxp480tAddress,
                               kI2CDevicesSysfs, error)) {
        std::cerr << "Err: " << error << ". Refusing access; no forced I2C access is used.\n";
        return 1;
    }

    i2c_device_t controller;
    const int rc = controller.start(adapter.device_path.c_str(), kDxp480tAddress);
    if (rc != 0) {
        std::cerr << "Err: cannot open " << adapter.device_path
                  << " at 0x26 (error " << rc << ").\n";
        return 1;
    }

    dxp480t_controller_info_t info;
    if (std::string(argv[2]) == "probe") {
        if (!identify_dxp480t_controller(controller, info, error)) {
            std::cerr << "Err: " << error << ".\n";
            return 1;
        }
        std::cout << "DXP480T Plus power controller identified on "
                  << adapter.device_path << " at 0x26; ID 0xa5b5, firmware 0x06.\n";
        return 0;
    }

    if (!set_dxp480t_power_white(controller, info, error)) {
        std::cerr << "Err: " << error << ".\n";
        return 1;
    }
    std::cout << "Steady-white initialization sent to the DXP480T Plus power LED. "
                 "Physical output requires visual confirmation.\n";
    return 0;
}
