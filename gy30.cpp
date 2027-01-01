#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <chrono>
#include <cstdint>
#include <iostream>
#include <optional>
#include <thread>

class Bh1750 {
public:
    Bh1750(const char* bus, std::uint8_t address) {
        fd_ = open(bus, O_RDWR);
        if (fd_ >= 0 && ioctl(fd_, I2C_SLAVE, address) < 0) {
            close(fd_);
            fd_ = -1;
        }
    }

    ~Bh1750() {
        if (fd_ >= 0) close(fd_);
    }

    // Copying would close the same file twice
    Bh1750(const Bh1750&) = delete;
    Bh1750& operator=(const Bh1750&) = delete;

    bool isOpen() const { return fd_ >= 0; }

    bool start() {
        const std::uint8_t command = 0x10;  // continuous H-resolution mode
        return write(fd_, &command, 1) == 1;
    }
    std::optional<double> readLux() {
	    std::uint8_t data[2];
	    if (read(fd_, data, 2) != 2) return std::nullopt;

	    return rawToLux(data[0], data[1]);
    }

    static double rawToLux(std::uint8_t high, std::uint8_t low) {
	    const std::uint16_t raw = (high << 8) | low;  // high byte first
	    return raw / 1.2;
    }


private:
    int fd_ = -1;
};

int main() {
    using namespace std::chrono_literals;

    Bh1750 sensor("/dev/i2c-1", 0x23);
    if (!sensor.isOpen() || !sensor.start()) {
        std::cerr << "Could not start the sensor\n";
        return 1;
    }

    while (true) {
        std::this_thread::sleep_for(200ms);  // allow time for a measurement

        if (const auto lux = sensor.readLux()) {
            std::cout << *lux << " lux\n";
        } else {
            std::cerr << "Read failed\n";
        }

        std::this_thread::sleep_for(800ms);
    }
}
