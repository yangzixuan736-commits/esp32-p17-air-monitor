#pragma once
#include <stdint.h>
#include <string.h>

// PMS5003 主动输出的 32 字节报文。单独放在这里，方便用已知字节序列测试。
class Pms5003 {
  uint8_t buf[32] = {};
  uint8_t count = 0;

  uint16_t wordAt(int pos) const {
    return (uint16_t(buf[pos]) << 8) | buf[pos + 1];
  }

public:
  uint16_t pm1 = 0, pm25 = 0, pm10 = 0;  // 大气环境值，单位 μg/m³
  uint8_t fault = 0;
  uint32_t rejected = 0;

  bool accept(uint8_t byteIn) {
    buf[count++] = byteIn;
    // 发生丢字节或校验失败时只滑过一个字节，再找帧头。
    while (count) {
      if (buf[0] == 0x42 && (count < 2 || buf[1] == 0x4D) &&
          (count < 4 || wordAt(2) == 28)) {
        if (count < sizeof(buf)) return false;
        uint16_t sum = 0;
        for (int i = 0; i < 30; ++i) sum += buf[i];
        if (sum == wordAt(30)) {
          count = 0;
          fault = buf[29];
          pm1  = wordAt(10);
          pm25 = wordAt(12);
          pm10 = wordAt(14);
          return true;
        }
        ++rejected;
      }
      --count;
      memmove(buf, buf + 1, count);
    }
    return false;
  }
};
