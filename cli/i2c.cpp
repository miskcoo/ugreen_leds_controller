
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <sys/ioctl.h>
#include <cerrno>

#include <unistd.h>
#include <fcntl.h>

#include "i2c.h"


i2c_device_t::~i2c_device_t() {
    if (_fd >= 0) close(_fd);
}

int i2c_device_t::start(const char *filename, uint16_t addr) {
    if (_fd >= 0) {
        close(_fd);
        _fd = -1;
    }
    _fd = open(filename, O_RDWR);

    if (_fd < 0) {
        return -errno;
    }

    int rc = ioctl(_fd, I2C_SLAVE, addr);
    if (rc < 0) {
        int error = errno;
        close(_fd);
        _fd = -1;
        return -error;
    }

    return 0;
};

std::vector<uint8_t> i2c_device_t::read_block_data(uint8_t command, uint32_t size) {
    if (_fd < 0) return { };

    if (size > I2C_SMBUS_BLOCK_MAX)
        return { };

    i2c_smbus_data smbus_data;
    smbus_data.block[0] = size;

    i2c_smbus_ioctl_data ioctl_data;
    ioctl_data.size = I2C_SMBUS_I2C_BLOCK_DATA;
    ioctl_data.read_write = I2C_SMBUS_READ;
    ioctl_data.command = command;
    ioctl_data.data = &smbus_data;

    int rc = ioctl(_fd, I2C_SMBUS, &ioctl_data);

    if (rc < 0) return { };

    std::vector<uint8_t> data;
    for (uint32_t i = 0; i < size; ++i)
        data.push_back(smbus_data.block[i + 1]);

    return data;
}

int i2c_device_t::write_block_data(uint8_t command, std::vector<uint8_t> data) {
    if (_fd < 0) return -1;

    uint32_t size = data.size();
    if (size > I2C_SMBUS_BLOCK_MAX)
        size = I2C_SMBUS_BLOCK_MAX;

    i2c_smbus_data smbus_data;
    smbus_data.block[0] = size;
    for (uint32_t i = 0; i < size; ++i)
        smbus_data.block[i + 1] = data[i];

    i2c_smbus_ioctl_data ioctl_data;
    ioctl_data.size = I2C_SMBUS_I2C_BLOCK_DATA;
    ioctl_data.read_write = I2C_SMBUS_WRITE;
    ioctl_data.command = command;
    ioctl_data.data = &smbus_data;

    int rc = ioctl(_fd, I2C_SMBUS, &ioctl_data);

    return rc;
}

uint8_t i2c_device_t::read_byte_data(uint8_t command) {
    uint8_t value = 0;
    read_byte_data(command, value);
    return value;
}

int i2c_device_t::read_byte_data(uint8_t command, uint8_t &value) {
    if (_fd < 0) return -1;

    i2c_smbus_data smbus_data{};

    i2c_smbus_ioctl_data ioctl_data{};
    ioctl_data.size = I2C_SMBUS_BYTE_DATA;
    ioctl_data.read_write = I2C_SMBUS_READ;
    ioctl_data.command = command;
    ioctl_data.data = &smbus_data;

    int rc = ioctl(_fd, I2C_SMBUS, &ioctl_data);

    if (rc < 0) return -errno;

    value = smbus_data.byte & 0xff;
    return 0;
}

int i2c_device_t::write_byte_data(uint8_t command, uint8_t value) {
    if (_fd < 0) return -1;

    i2c_smbus_data smbus_data{};
    smbus_data.byte = value;

    i2c_smbus_ioctl_data ioctl_data{};
    ioctl_data.size = I2C_SMBUS_BYTE_DATA;
    ioctl_data.read_write = I2C_SMBUS_WRITE;
    ioctl_data.command = command;
    ioctl_data.data = &smbus_data;

    int rc = ioctl(_fd, I2C_SMBUS, &ioctl_data);
    return rc < 0 ? -errno : 0;
}

void i2c_device_t::wait_us(unsigned int usec) {
    if (usec > 0) usleep(usec);
}
