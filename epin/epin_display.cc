#include "epin_display.h"

#include <cstring>

#include <esp_timer.h>

namespace {
uint32_t NowMs() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }
}  // namespace

// Layar bulat: geser bar atas dan bawah agar tidak terpotong
void EpinDisplay::SetupUI() {
    SpiLcdDisplay::SetupUI();
    DisplayLockGuard lock(this);
    if (top_bar_) lv_obj_set_style_translate_y(top_bar_, 22, 0);
    if (status_bar_) lv_obj_set_style_translate_y(status_bar_, 22, 0);
    if (bottom_bar_) lv_obj_set_style_translate_y(bottom_bar_, -24, 0);
}

bool EpinDisplay::SetEmotion(const char* emotion) {
    emotion_at_ = NowMs();
    emotion_ = FaceFromEmotion(emotion);
    return SpiLcdDisplay::SetEmotion(emotion);
}

void EpinDisplay::SetChatMessage(const char* role, const char* content) {
    const bool filled = content != nullptr && content[0] != '\0';
    if (role != nullptr && std::strcmp(role, "system") == 0) {
        system_text_ = filled;
    } else if (role != nullptr && std::strcmp(role, "user") == 0) {
        thinking_ = filled;  // ucapan sudah dikenali, menunggu jawaban
    } else if (filled) {
        thinking_ = false;
    }
    SpiLcdDisplay::SetChatMessage(role, content);
}

void EpinDisplay::ClearChatMessages() {
    system_text_ = false;
    thinking_ = false;
    SpiLcdDisplay::ClearChatMessages();
}

void EpinDisplay::ShowNotification(const char* notification, int duration_ms) {
    notice_until_ = NowMs() + static_cast<uint32_t>(duration_ms);
    SpiLcdDisplay::ShowNotification(notification, duration_ms);
}

bool EpinDisplay::NeedsText() {
    return system_text_ || static_cast<int32_t>(notice_until_ - NowMs()) > 0;
}

Face EpinDisplay::EmotionFace() {
    return NowMs() - emotion_at_ < 3000 ? emotion_.load() : Face::kNone;
}
