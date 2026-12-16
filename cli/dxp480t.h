#ifndef __UGREEN_DXP480T_H__
#define __UGREEN_DXP480T_H__

#include <stdint.h>
#include <string>

#include "i2c.h"

struct dxp480t_controller_info_t {
    uint8_t firmware_version = 0;
};

bool identify_dxp480t_controller(i2c_byte_data_transport_t &bus,
                                  dxp480t_controller_info_t &info,
                                  std::string &error);
bool set_dxp480t_power_white(i2c_byte_data_transport_t &bus,
                              dxp480t_controller_info_t &info,
                              std::string &error);

#endif
