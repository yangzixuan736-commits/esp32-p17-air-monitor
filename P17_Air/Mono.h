#pragma once
#include <Arduino.h>
#include <Wire.h>

// 128 x 64 SSD1306。每字节是同一列上相邻的 8 个像素，最低位在上。
class Mono {
  uint8_t frame[1024] = {};
  uint8_t address = 0;

  bool send(uint8_t mode, const uint8_t *data, size_t n) {
    Wire.beginTransmission(address);
    Wire.write(mode);
    Wire.write(data, n);
    return Wire.endTransmission() == 0;
  }

  // 自绘 5 x 7 字形，每项 5 列。只收录界面需要的字符，未知字符画空格。
  static const uint8_t *glyph(char c) {
    static const char keys[] = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-.:/!?%+";
    static const uint8_t columns[][5] = {
      {0,0,0,0,0},
      {62,65,65,65,62}, {0,66,127,64,0}, {98,81,81,81,78}, {34,65,73,73,54},
      {24,20,18,127,16}, {39,69,69,69,57}, {62,73,73,73,50}, {1,1,113,9,7},
      {54,73,73,73,54}, {38,73,73,73,62},
      {126,9,9,9,126}, {127,73,73,73,54}, {62,65,65,65,34}, {127,65,65,34,28},
      {127,73,73,73,65}, {127,9,9,9,1}, {62,65,73,73,58}, {127,8,8,8,127},
      {0,65,127,65,0}, {32,64,65,63,1}, {127,8,20,34,65}, {127,64,64,64,64},
      {127,2,12,2,127}, {127,4,8,16,127}, {62,65,65,65,62}, {127,9,9,9,6},
      {62,65,81,33,94}, {127,9,25,41,70}, {38,73,73,73,50}, {1,1,127,1,1},
      {63,64,64,64,63}, {31,32,64,32,31}, {63,64,56,64,63}, {99,20,8,20,99},
      {3,4,120,4,3}, {97,81,73,69,67},
      {8,8,8,8,8}, {0,96,96,0,0}, {0,54,54,0,0}, {96,16,8,4,3},
      {0,0,95,0,0}, {2,1,81,9,6}, {99,19,8,100,99}, {8,8,62,8,8}
    };
    static_assert(sizeof(columns) / 5 == sizeof(keys) - 1, "Font length");
    if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
    const char *at = strchr(keys, c);
    return columns[(at && c) ? at - keys : 0];
  }

public:
  bool begin(uint8_t addr = 0x3C) {
    if (!Wire.begin(21, 22, 400000)) return false;
    address = addr;
    const uint8_t init[] = {
      0xAE, 0xD5, 0x80, 0xA8, 63, 0xD3, 0, 0x40, 0x8D, 0x14,
      0x20, 0, 0xA1, 0xC8, 0xDA, 0x12, 0x81, 0x8F, 0xD9, 0xF1,
      0xDB, 0x40, 0xA4, 0xA6, 0xAF
    };
    if (send(0, init, sizeof(init)) && flush()) return true;
    address = 0;
    return false;
  }

  bool flush() {
    if (!address) return false;
    const uint8_t range[] = {0x21, 0, 127, 0x22, 0, 7};
    if (!send(0, range, sizeof(range))) return false;
    // 每包只用 17 字节，兼容较小的 Wire 发送缓冲区。
    for (size_t i = 0; i < sizeof(frame); i += 16)
      if (!send(0x40, frame + i, 16)) return false;
    return true;
  }

  void clear() { memset(frame, 0, sizeof(frame)); }

  void pixel(int x, int y, bool on = true) {
    if (x < 0 || x >= 128 || y < 0 || y >= 64) return;
    uint8_t &cell = frame[(y >> 3) * 128 + x];
    uint8_t bit = 1U << (y & 7);
    if (on) cell |= bit;
    else cell &= ~bit;
  }

  void box(int x, int y, int w, int h, bool on = true) {
    for (int row = 0; row < h; ++row)
      for (int col = 0; col < w; ++col) pixel(x + col, y + row, on);
  }

  void disc(int x, int y, int radius, bool on = true) {
    for (int dy = -radius; dy <= radius; ++dy)
      for (int dx = -radius; dx <= radius; ++dx)
        if (dx * dx + dy * dy <= radius * radius) pixel(x + dx, y + dy, on);
  }

  void text(int x, int y, const char *s, int scale = 1, bool on = true) {
    while (*s && x < 128) {
      const uint8_t *g = glyph(*s++);
      for (int col = 0; col < 5; ++col)
        for (int row = 0; row < 7; ++row)
          if (g[col] & (1U << row)) box(x + col * scale, y + row * scale, scale, scale, on);
      x += 6 * scale;
    }
  }
};
