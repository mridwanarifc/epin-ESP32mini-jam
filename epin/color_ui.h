// Pewarnaan layar bulat 240x240. C++ murni supaya bisa diuji di komputer.
#pragma once
#include <cstdint>

#include "face_core.h"

namespace colorui {
enum Pen : uint8_t {
    kBlack, kWhite, kCyan, kPink, kYellow, kOrange, kRed, kGreen, kDarkGreen, kBlue, kPurple, kGrey
};

struct Scene {
    const uint8_t* fb;           // gambar 1-bit 128x64
    const uint8_t* ink;          // warna per piksel (4 bit); nullptr = wajah
    Face face = Face::kSiaga;
    bool clock = false;          // jam standby: skala lebih kecil + cincin detik
    int second = 0;
};

// Isi kotak (x0, y0, w, h) pada layar; hasil RGB565 dengan byte tertukar untuk SPI
void Render(const Scene& s, int x0, int y0, int w, int h, uint16_t* out);
}  // namespace colorui
