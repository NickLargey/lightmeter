#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <optional>
#include <iostream>

// I2C ADDRESS CONSTANT
constexpr std::uint8_t kAddress = 0x39;

// REGISTER CONSTANTS
constexpr std::uint8_t kEnable = 0x80;
constexpr std::uint8_t kTime = 0x81;
constexpr std::uint8_t kID = 0x92;
constexpr std::uint8_t kLowStep = 0xCA;
constexpr std::uint8_t kHighStep = 0xCB;
constexpr std::uint8_t kGain = 0xAA;

// REGISTER VALUE CONSTANTS
constexpr std::uint8_t kPowerOn = 0x01;
constexpr std::uint8_t kAtimeValue = 29;
constexpr std::uint16_t kAstepValue = 599;
constexpr std::uint8_t kGainMask = 0x1F;
constexpr std::uint8_t kGain8x = 0x04;

class AS7341 {
public:
  AS7341(const char* bus, std::uint8_t address){
    fd_ = open(bus, O_RDWR);
      if (fd_ >= 0 && ioctl(fd_, I2C_SLAVE, address) < 0) {
          close(fd_);
          fd_ = -1;
      }
  }

  ~AS7341() {
        if (fd_ >= 0) close(fd_);
    }

  // Copying would close the same file twice
  AS7341(const AS7341&) = delete;
  AS7341& operator=(const AS7341&) = delete;

  bool isOpen() const { return fd_ >= 0; }

  // Helper function to format & print byte value from register
  bool printRegister(const char* name, std::uint8_t reg) const {
    const auto value = readRegister(reg);
    if (!value) {
      std::printf("%s: read failed\n", name);
      return false;
    }
    std::printf("%s: 0x%02X\n", name, static_cast<unsigned>(*value));
    return true;
  }

  bool start() {
    return updateRegister(kEnable, kPowerOn, kPowerOn)
        && writeRegister(kTime, kAtimeValue)
        && writeRegister(kLowStep, kAstepValue & 0xFF)
        && writeRegister(kHighStep, kAstepValue >> 8)
        && updateRegister(kGain, kGainMask, kGain8x);
  }

private:
  int fd_ = -1;
    
  // Change only the bits selected by mask
  bool updateRegister(std::uint8_t reg, std::uint8_t mask, std::uint8_t value) {
    const auto current = readRegister(reg);
    if (!current) return false;

    const auto updated = static_cast<std::uint8_t>((*current & ~mask) | (value & mask));
    return writeRegister(reg, updated);
  }

  // Write the register address, then read the one-byte value
  std::optional<std::uint8_t> readRegister(std::uint8_t reg) const {
    if (write(fd_, &reg, 1) != 1) return std::nullopt;
    
    std::uint8_t value = 0;
    if (read(fd_, &value, 1) != 1) return std::nullopt;
    return value;
    }
  
  // Write one byte value to desired register
  bool writeRegister(std::uint8_t reg, std::uint8_t value) {
    const std::uint8_t buffer[2] = {reg, value};
    return write(fd_, buffer, sizeof(buffer)) == sizeof(buffer);
  }
};
    
int main() {
    AS7341 sensor("/dev/i2c-1", kAddress);
    if (!sensor.isOpen() || !sensor.start()) {
        std::cerr << "Could not start the sensor\n";
        return 1;
    }  
        
    sensor.printRegister("ID", kID);
    sensor.printRegister("ENABLE", kEnable);  
    sensor.printRegister("ATIME", kTime);  
    sensor.printRegister("low ASTEP", kLowStep);  
    sensor.printRegister("high ASTEP", kHighStep);  
    sensor.printRegister("GAIN", kGain);  

    return 0;
}