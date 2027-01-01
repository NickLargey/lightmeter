#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <optional>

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

class AS7341() {
public:
  
  AS7341(const char* bus, std::uint8_t address){
    fd = open(bus, O_RDWR);
    if (fd < 0 || ioctl(fd, I2C_SLAVE, address) < 0) {
      std::perror("I2C setup");
      return 1;
    }
  }

  ~AS7341() {
        if (fd >= 0) close(fd);
    }

  // Copying would close the same file twice
  AS7341(const AS7341&) = delete;
  AS7341& operator=(const AS7341&) = delete;

  bool isOpen() const { return fd >= 0; }

  // Change only the bits selected by mask
bool updateRegister(std::uint8_t reg, std::uint8_t mask, std::uint8_t value) {
    const auto current = readRegister(reg);
    if (!current) return false;

    const auto updated =
        static_cast<std::uint8_t>((*current & ~mask) | (value & mask));
    return writeRegister(reg, updated);
}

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

bool start() {
    return updateRegister(kEnable, kPowerOn, kPowerOn)
        && writeRegister(kTime, kAtimeValue)
        && writeRegister(kLowStep, kAstepValue & 0xFF)
        && writeRegister(kHighStep, kAstepValue >> 8)
        && updateRegister(kGain, kGainMask, kGain8x);
}

private:
    int fd = -1;
  }
    
int main() {
    AS7341 sensor("/dev/i2c-1", 0x39);
    if (!sensor.isOpen() || !sensor.start()) {
        std::cerr << "Could not start the sensor\n";
        return 1;
    }
      
    const auto id = readRegister(fd, kID);
    const auto enable = readRegister(fd, kEnable);
    const auto gain = readRegister(fd, kGain);
    
    std::uint8_t lowStepByte = kAstepValue;
    std::uint8_t highStepByte = kAstepValue >> 8;
    
    writeRegister(fd, kTime, kAtimeValue);
    writeRegister(fd, kLowStep, lowStepByte);
    writeRegister(fd, kHighStep, highStepByte);
    
    
    
    if (!writeRegister(fd, kTime, kAtimeValue) ||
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