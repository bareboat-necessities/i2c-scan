#include "device_catalog.hpp"

#include <cerrno>
#include <charconv>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace {

constexpr std::string_view default_bus = "/dev/i2c-1";

constexpr std::string_view help_text =
    "Usage: i2c-scan [--all-addresses] [BUS]\n"
    "Scan a Linux I2C bus and show possible devices for each responding address.\n"
    "\n"
    "BUS is a decimal bus number or an absolute device path (default: /dev/i2c-1).\n"
    "      --all-addresses  Include reserved addresses (0x00-0x7f).\n"
    "  -h, --help           Show this help.\n"
    "  -V, --version        Show the program version.\n";

class I2cBus {
public:
    explicit I2cBus(const std::string& path) : fd_(::open(path.c_str(), O_RDWR | O_CLOEXEC))
    {
        if (fd_ < 0) {
            throw std::system_error(errno, std::generic_category(), "cannot open " + path);
        }
    }

    ~I2cBus()
    {
        ::close(fd_);
    }

    I2cBus(const I2cBus&) = delete;
    I2cBus& operator=(const I2cBus&) = delete;

    unsigned long capabilities() const
    {
        unsigned long features = 0;
        if (::ioctl(fd_, I2C_FUNCS, &features) < 0) {
            throw std::system_error(errno, std::generic_category(), "cannot query I2C adapter capabilities");
        }
        return features;
    }

    bool select(unsigned int address) const
    {
        if (::ioctl(fd_, I2C_SLAVE, static_cast<unsigned long>(address)) >= 0) {
            return true;
        }

        const int error = errno;
        if (error == EBUSY) {
            return false; // A kernel driver already owns this address.
        }

        std::ostringstream message;
        message << "cannot select I2C address 0x" << std::hex << address;
        throw std::system_error(error, std::generic_category(), message.str());
    }

    bool responds(bool read_byte) const
    {
        i2c_smbus_data data{};
        i2c_smbus_ioctl_data transaction{
            read_byte ? static_cast<__u8>(I2C_SMBUS_READ) : static_cast<__u8>(I2C_SMBUS_WRITE),
            0,
            read_byte ? static_cast<__u32>(I2C_SMBUS_BYTE) : static_cast<__u32>(I2C_SMBUS_QUICK),
            read_byte ? &data : nullptr,
        };
        return ::ioctl(fd_, I2C_SMBUS, &transaction) >= 0;
    }

private:
    int fd_;
};

std::string bus_path(std::string_view bus)
{
    if (bus.starts_with('/')) {
        return std::string(bus);
    }

    unsigned int number = 0;
    const auto [end, error] = std::from_chars(bus.data(), bus.data() + bus.size(), number);
    if (error != std::errc{} || end != bus.data() + bus.size()) {
        throw std::invalid_argument("BUS must be a decimal bus number or an absolute device path");
    }
    return "/dev/i2c-" + std::to_string(number);
}

void scan(const I2cBus& bus, bool all_addresses)
{
    const auto features = bus.capabilities();
    const bool can_read_byte = (features & I2C_FUNC_SMBUS_READ_BYTE) != 0;
    const bool can_write_quick = (features & I2C_FUNC_SMBUS_QUICK) != 0;
    if (!can_read_byte && !can_write_quick) {
        throw std::runtime_error("adapter supports neither SMBus read-byte nor SMBus quick-write probes");
    }
    if (!can_read_byte) {
        std::cerr << "i2c-scan: adapter lacks SMBus read-byte support, skipping 0x30-0x37 and 0x50-0x57\n";
    }
    if (!can_write_quick) {
        std::cerr << "i2c-scan: adapter lacks SMBus quick-write support, skipping addresses outside 0x30-0x37 and 0x50-0x57\n";
    }

    const unsigned int first = all_addresses ? 0x00 : 0x08;
    const unsigned int last = all_addresses ? 0x7f : 0x77;
    for (unsigned int address = first; address <= last; ++address) {
        // Match i2cdetect's automatic method. Avoid quick writes on EEPROM ranges.
        const bool read_byte = (address >= 0x30 && address <= 0x37) ||
                               (address >= 0x50 && address <= 0x57);
        if ((read_byte ? can_read_byte : can_write_quick) && bus.select(address) && bus.responds(read_byte)) {
            std::cout << "Found Address 0x" << std::hex << address << std::dec << '\n';
            print_device_candidates(std::cout, static_cast<std::uint8_t>(address));
        }
    }
}

int run(int argc, char* argv[])
{
    bool all_addresses = false;
    bool options = true;
    std::string path;
    for (int i = 1; i < argc; ++i) {
        const std::string_view argument = argv[i];
        if (options && argument == "--") {
            options = false;
        } else if (options && (argument == "--help" || argument == "-h")) {
            std::cout << help_text;
            return EXIT_SUCCESS;
        } else if (options && (argument == "--version" || argument == "-V")) {
            std::cout << "i2c-scan " I2C_SCAN_VERSION "\n";
            return EXIT_SUCCESS;
        } else if (options && argument == "--all-addresses") {
            all_addresses = true;
        } else if (options && argument.starts_with('-')) {
            throw std::invalid_argument("unknown option " + std::string(argument));
        } else if (!path.empty()) {
            throw std::invalid_argument("expected at most one BUS");
        } else {
            path = bus_path(argument);
        }
    }
    if (path.empty()) {
        path = default_bus;
    }

    const I2cBus bus(path);
    scan(bus, all_addresses);
    return EXIT_SUCCESS;
}

} // namespace

int main(int argc, char* argv[])
{
    try {
        return run(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << "i2c-scan: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
