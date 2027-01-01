#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <optional>

constexpr std::uint8_t kEnable = 0x80;
constexpr std::uint8_t kTime = 0x81;
constexpr std::uint8_t kID = 0x92;
constexpr std::uint8_t kLowStep = 0xCA;
constexpr std::uint8_t kHighStep = 0xCB;
constexpr std::uint8_t kGain = 0xAA;

// Write the register address, then read the one-byte value
std::optional<std::uint8_t> readRegister(int fd, std::uint8_t reg) {
    if (write(fd, &reg, 1) != 1) return std::nullopt;

    std::uint8_t value = 0;
    if (read(fd, &value, 1) != 1) return std::nullopt;
    return value;
}

// Write one byte value to desired register
bool writeRegister(int fd, std::uint8_t reg, std::uint8_t value) {
    const std::uint8_t buffer[2] = {reg, value};
    return write(fd, buffer, sizeof(buffer)) == sizeof(buffer);
}

// Helper function to format & print byte value from register
bool printRegister(int fd, const char* name, std::uint8_t reg) {
    const auto value = readRegister(fd, reg);
    if (!value) {
        std::printf("%s: read failed\n", name);
        return false;
    }
    std::printf("%s: 0x%02X\n", name, static_cast<unsigned>(*value));
    return true;
}

int main() {
    const int fd = open("/dev/i2c-1", O_RDWR);
    if (fd < 0 || ioctl(fd, I2C_SLAVE, 0x39) < 0) {
        std::perror("I2C setup");
        return 1;
    }

    const auto id = readRegister(fd, kID);
    const auto enable = readRegister(fd, kEnable);
    const auto gain = readRegister(fd, kGain);

    if (!enable || !writeRegister(fd, kEnable, *enable | 0x01)) {
      std::puts("Power on failed");
      close(fd);
      return 1;
    }
    
    std::uint16_t stepBytes = 599;
    std::uint8_t lowStepByte = stepBytes;
    std::uint8_t highStepByte = stepBytes >> 8;
    
    writeRegister(fd, kTime, 29);
    writeRegister(fd, kLowStep, lowStepByte);
    writeRegister(fd, kHighStep, highStepByte);
    
    
    
    if (!writeRegister(fd, kTime, 29) ||
    !writeRegister(fd, kLowStep, lowStepByte) ||
    !writeRegister(fd, kHighStep, highStepByte)) {
      std::puts("Timing setup failed");
      close(fd);
      return 1;
    }
    
    const auto newGain = static_cast<std::uint8_t>((*gain & ~0x1F) | 0x04);
    writeRegister(fd, kGain, newGain);

    if (!gain ||
      !writeRegister(fd, kGain, static_cast<std::uint8_t>((*gain & ~0x1F) | 0x04))) {
      std::puts("Gain setup failed");
      close(fd);
      return 1;
    }
        
    printRegister(fd, "ENABLE", kEnable);  
    printRegister(fd, "ATIME", kTime);  
    printRegister(fd, "low ASTEP", kLowStep);  
    printRegister(fd, "high ASTEP", kHighStep);  
    printRegister(fd, "GAIN", kGain);  

    close(fd);

    if (!id) {
        std::puts("Read failed");
        return 1;
    }

    std::printf("ID register: 0x%02X\n", static_cast<unsigned>(*id));
    
    const unsigned partNum =  (*id >> 2) & 0x3F;
    std::printf("Part number: 0x%02X\n", partNum);

    return 0;
}