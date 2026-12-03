#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string_view>

#include <linux/i2c-dev.h>
#include <linux/i2c.h>

namespace {

unsigned int selected_address = 0;
bool address_is_selected = false;
unsigned long capabilities = 0;

[[noreturn]] void unexpected_ioctl()
{
    std::fputs("unexpected ioctl in simulated I2C adapter\n", stderr);
    std::exit(125);
}

int probe(i2c_smbus_ioctl_data* request)
{
    if (!address_is_selected || request->command != 0) {
        unexpected_ioctl();
    }
    address_is_selected = false;

    const bool read_byte = (selected_address >= 0x30 && selected_address <= 0x37) ||
                           (selected_address >= 0x50 && selected_address <= 0x57);
    if (read_byte) {
        if ((capabilities & I2C_FUNC_SMBUS_READ_BYTE) == 0 || request->size != I2C_SMBUS_BYTE ||
            request->read_write != I2C_SMBUS_READ || request->data == nullptr) {
            unexpected_ioctl();
        }
        request->data->byte = 0x42;
    } else if ((capabilities & I2C_FUNC_SMBUS_QUICK) == 0 || request->size != I2C_SMBUS_QUICK ||
               request->read_write != I2C_SMBUS_WRITE || request->data != nullptr) {
        unexpected_ioctl();
    }

    switch (selected_address) {
    case 0x00:
    case 0x03:
    case 0x08:
    case 0x36:
    case 0x50:
    case 0x68:
    case 0x77:
    case 0x78:
    case 0x7f:
        return 0;
    default:
        errno = ENXIO;
        return -1;
    }
}

} // namespace

extern "C" int __wrap_ioctl(int, unsigned long operation, ...)
{
    const char* setting = std::getenv("I2C_SCAN_TEST_MODE");
    const std::string_view mode = setting == nullptr ? "both" : setting;
    va_list args;
    va_start(args, operation);
    switch (operation) {
    case I2C_FUNCS: {
        auto* result = va_arg(args, unsigned long*);
        va_end(args);
        if (mode != "none") {
            if (mode != "read-only") {
                capabilities |= I2C_FUNC_SMBUS_QUICK;
            }
            if (mode != "quick-only") {
                capabilities |= I2C_FUNC_SMBUS_READ_BYTE;
            }
        }
        *result = capabilities;
        return 0;
    }
    case I2C_SLAVE: {
        selected_address = static_cast<unsigned int>(va_arg(args, unsigned long));
        va_end(args);
        address_is_selected = false;
        if (selected_address == 0x54) {
            errno = EBUSY;
            return -1;
        }
        if (selected_address == 0x68 && mode == "select-error") {
            errno = EINVAL;
            return -1;
        }
        address_is_selected = true;
        return 0;
    }
    case I2C_SMBUS: {
        auto* request = va_arg(args, i2c_smbus_ioctl_data*);
        va_end(args);
        return probe(request);
    }
    default:
        va_end(args);
        unexpected_ioctl();
    }
}

// With _TIME_BITS=64, 32-bit glibc redirects ioctl calls to this symbol.
extern "C" int __wrap___ioctl_time64(int, unsigned long, ...)
    __attribute__((alias("__wrap_ioctl")));
