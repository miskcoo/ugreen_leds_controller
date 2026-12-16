#ifndef __UGREEN_I2C_H__
#define __UGREEN_I2C_H__

#include <stdint.h>
#include <string>
#include <vector>

class i2c_byte_data_transport_t {
public:
    virtual ~i2c_byte_data_transport_t() = default;
    virtual int read_byte_data(uint8_t command, uint8_t &value) = 0;
    virtual int write_byte_data(uint8_t command, uint8_t value) = 0;
    virtual void wait_us(unsigned int usec) = 0;
};

struct i2c_adapter_info_t {
    std::string bus_name;
    std::string device_path;
    std::string adapter_name;
};

bool find_unique_i801_adapter(const std::string &sysfs_root,
                              i2c_adapter_info_t &adapter,
                              std::string &error);
bool i2c_address_unclaimed(const std::string &bus_name, uint8_t address,
                           const std::string &sysfs_devices_root,
                           std::string &error);

class i2c_device_t : public i2c_byte_data_transport_t {

private:
    int _fd = -1;

public:
    ~i2c_device_t();

    int start(const char *filename, uint16_t addr);
    std::vector<uint8_t> read_block_data(uint8_t command, uint32_t size);
    int write_block_data(uint8_t command, std::vector<uint8_t> data);
    uint8_t read_byte_data(uint8_t command);
    int read_byte_data(uint8_t command, uint8_t &value) override;
    int write_byte_data(uint8_t command, uint8_t value) override;
    void wait_us(unsigned int usec) override;

};

#endif
