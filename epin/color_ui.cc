#include "color_ui.h"

#include <cmath>

namespace colorui {
namespace {
constexpr uint16_t Rgb(int r, int g, int b) {
    const uint16_t c = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
    return static_cast<uint16_t>((c >> 8) | (c << 8));
}

const uint16_t kPalette[] = {
    Rgb(0, 0, 0),       Rgb(255, 255, 255), Rgb(0, 230, 255),  Rgb(255, 80, 170),
    Rgb(255, 225, 0),   Rgb(255, 140, 0),   Rgb(255, 50, 40),  Rgb(70, 255, 100),
    Rgb(0, 170, 80),    Rgb(60, 130, 255),  Rgb(180, 110, 255), Rgb(120, 130, 150)};

// Warna wajah berdasarkan bagian: mata, mulut, dan hiasan
Pen FacePen(Face face, int x, int y) {
    const int line = face == Face::kDengar ? 49 : face == Face::kSenang ? 39
                     : face == Face::kBicara || face == Face::kKaget ? 43 : 46;
    const bool mouth = y >= line && x > 30 && x < 98;
    switch (face) {
        case Face::kSenang: return mouth ? kPink : kYellow;
        case Face::kSayang: return mouth ? kWhite : kPink;
        case Face::kSedih:  return x < 36 && y >= 37 ? kCyan : mouth ? kWhite : kBlue;
        case Face::kMarah:  return mouth ? kOrange : kRed;
        case Face::kDengar: return x < 18 || x > 110 ? kGreen : mouth ? kPink : kCyan;
        case Face::kPikir:  return mouth ? kYellow : kPurple;
        case Face::kBicara: return mouth ? kPink : kGreen;
        case Face::kKaget:  return mouth ? kOrange : kWhite;
        case Face::kKedip:  return mouth ? kPink : kCyan;
        case Face::kBingung:return x >= 105 && y < 30 ? kYellow : mouth ? kOrange : kPurple;
        case Face::kTidur:  return x >= 94 && y < 30 ? kYellow : mouth ? kPink : kBlue;
        default:            return mouth ? kPink : kCyan;
    }
}

// Posisi 60 titik detik, mulai dari jam 12
struct Ring {
    int x[60], y[60];
    Ring() {
        for (int i = 0; i < 60; ++i) {
            const float a = i * 6.2831853f / 60;
            x[i] = 120 + static_cast<int>(std::lround(112 * std::sin(a)));
            y[i] = 120 - static_cast<int>(std::lround(112 * std::cos(a)));
        }
    }
};
}  // namespace

void Render(const Scene& s, int x0, int y0, int w, int h, uint16_t* out) {
    const int gw = s.clock ? 192 : 208, gh = gw / 2;
    const int left = (240 - gw) / 2, top = (240 - gh) / 2;
    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < w; ++i) {
            uint16_t color = 0;
            const int px = x0 + i - left, py = y0 + j - top;
            if (px >= 0 && px < gw && py >= 0 && py < gh) {
                const int sx = px * 128 / gw, sy = py * 64 / gh;
                if (s.fb[(sy / 8) * 128 + sx] & (1 << (sy % 8))) {
                    const int n = sy * 128 + sx;
                    const int pen = s.ink ? (s.ink[n / 2] >> ((n & 1) * 4)) & 15 : FacePen(s.face, sx, sy);
                    color = kPalette[pen];
                }
            }
            out[j * w + i] = color;
        }
    }
    if (!s.clock) return;
    static const Ring ring;
    for (int k = 0; k < 60; ++k) {
        const int r = k == s.second ? 6 : k % 5 == 0 ? 4 : 3;
        // Detik yang sudah lewat berwarna pelangi, sisanya titik redup
        const uint16_t color = k == s.second ? kPalette[kWhite]
                               : k > s.second ? Rgb(45, 50, 65)
                               : kPalette[k < 15 ? kCyan : k < 30 ? kGreen : k < 45 ? kYellow : kPink];
        for (int dy = -r; dy <= r; ++dy) {
            const int y = ring.y[k] + dy - y0;
            if (y < 0 || y >= h) continue;
            for (int dx = -r; dx <= r; ++dx) {
                const int x = ring.x[k] + dx - x0;
                if (x >= 0 && x < w && dx * dx + dy * dy <= r * r) out[y * w + x] = color;
            }
        }
    }
}
}  // namespace colorui
