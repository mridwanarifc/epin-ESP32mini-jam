import json, pathlib, shutil, subprocess, sys
root = pathlib.Path(sys.argv[1])
here = pathlib.Path(__file__).parent
for f in ('epin_tool.cc', 'epin_tool.h', 'epin_game.cc', 'epin_game.h', 'game_core.cc', 'game_core.h',
          'face_core.cc', 'face_core.h', 'epin_display.cc', 'epin_display.h',
          'radio.cc', 'radio.h', 'color_ui.cc', 'color_ui.h'):
    shutil.copy(here / f, root / 'main' / f)

# Daftar stasiun radio dicek saat build
subprocess.run([sys.executable, str(here / 'cek_radio.py'), str(root / 'main' / 'radio_stations.h')], check=True)

def sisip(path, cari, baru):
    p = root / path
    s = p.read_text()
    assert s.count(cari) >= 1, f'{path}: tidak menemukan {cari!r}'
    p.write_text(s.replace(cari, baru, 1))

sisip('main/CMakeLists.txt', '"mcp_server.cc"\n', '"mcp_server.cc"\n            "epin_tool.cc"\n            "epin_game.cc"\n            "game_core.cc"\n            "face_core.cc"\n            "epin_display.cc"\n            "radio.cc"\n            "color_ui.cc"\n')
sisip('main/CMakeLists.txt', '                        mbedtls\n', '                        mbedtls\n                        esp_http_client\n')
sisip('main/application.cc', '#include "application.h"\n', '#include "application.h"\n#include "epin_tool.h"\n')
sisip('main/application.cc', 'mcp_server.AddCommonTools();\n', 'mcp_server.AddCommonTools();\n    RegisterEpinTools();\n')

# Hotspot: Epin-XXXX (akhiran unik dari alamat MAC). Nama perangkat di router: Epin
board = 'main/boards/common/wifi_board.cc'
sisip(board, 'config.ssid_prefix = "Xiaozhi";', 'config.ssid_prefix = "Epin";')
sisip(board, 'snprintf(hostname, sizeof(hostname), "%s-%02X%02X", config.ssid_prefix.c_str(), mac[4], mac[5]);',
      'snprintf(hostname, sizeof(hostname), "%s", config.ssid_prefix.c_str());')

# Nama perangkat yang dilaporkan ke server (wajib huruf kecil)
sisip('main/CMakeLists.txt', 'BOARD_NAME=\\"${BOARD_NAME}\\"', 'BOARD_NAME=\\"epin\\"')

# Board ESP32-S3 + LCD GC9A01
papan = root / 'main/boards/epin-s3-gc9a01'
papan.mkdir(parents=True, exist_ok=True)
for f in ('config.json', 'config.h', 'epin_s3_board.cc'):
    shutil.copy(here / 'board' / f, papan / f)
sisip('main/Kconfig.projbuild', '    config BOARD_TYPE_BREAD_COMPACT_ESP32\n',
      '    config BOARD_TYPE_EPIN_S3_GC9A01\n'
      '        bool "Epin ESP32-S3 GC9A01"\n'
      '        depends on IDF_TARGET_ESP32S3\n'
      '    config BOARD_TYPE_BREAD_COMPACT_ESP32\n')
sisip('main/CMakeLists.txt', 'elseif(CONFIG_BOARD_TYPE_BREAD_COMPACT_ESP32)\n',
      'elseif(CONFIG_BOARD_TYPE_EPIN_S3_GC9A01)\n'
      '    set(BOARD_DIR "epin-s3-gc9a01")\n'
      '    set(BUILTIN_TEXT_FONT font_noto_sans_basic_14_1)\n'
      '    set(BUILTIN_ICON_FONT font_material_symbols_14_1)\n'
      'elseif(CONFIG_BOARD_TYPE_BREAD_COMPACT_ESP32)\n')

# Radio: menjaga speaker tetap menyala saat memutar di luar percakapan
sisip('main/audio/audio_service.h', '    void ResetDecoder();\n',
      '    void ResetDecoder();\n'
      '    void KeepOutputAlive() {\n'
      '        last_output_time_ = std::chrono::steady_clock::now();\n'
      '        if (!codec_->output_enabled()) {\n'
      '            esp_timer_stop(audio_power_timer_);\n'
      '            esp_timer_start_periodic(audio_power_timer_, AUDIO_POWER_CHECK_INTERVAL_MS * 1000);\n'
      '            codec_->EnableOutput(true);\n'
      '        }\n'
      '    }\n')

# Radio: sambungan server diputus selama radio menyala, lalu dibuat lagi
sisip('main/application.h', '    void ResetProtocol();\n',
      '    void ResetProtocol();\n    void ResumeProtocol();\n')
# Objek OTA sudah dihapus setelah aktivasi, jadi jenis protokol dibaca dari Settings
sisip('main/application.cc', 'if (ota_->HasMqttConfig()) {',
      'if (ota_ ? ota_->HasMqttConfig() : !Settings("mqtt", false).GetString("endpoint").empty()) {')
sisip('main/application.cc', '} else if (ota_->HasWebsocketConfig()) {',
      '} else if (!ota_ || ota_->HasWebsocketConfig()) {')
app = root / 'main/application.cc'
app.write_text(app.read_text() + '''
void Application::ResumeProtocol() {
    Schedule([this]() {
        if (protocol_ || !startup_completed_) return;
        InitializeProtocol();
        Board::GetInstance().GetDisplay()->SetStatus(Lang::Strings::STANDBY);
    });
}
''')

# Radio: task audio dan codec Opus (milik asisten) dilepas agar dekoder MP3 kebagian RAM
sisip('main/audio/audio_service.h', '    void ResetDecoder();\n',
      '    void ResetDecoder();\n    void SuspendForRadio();\n    void ResumeFromRadio();\n')
audio = root / 'main/audio/audio_service.cc'
audio.write_text(audio.read_text() + '''
void AudioService::SuspendForRadio() {
    if (service_stopped_.load()) return;
    Stop();
    vTaskDelay(pdMS_TO_TICKS(500));  // tunggu task audio selesai
    std::unique_lock<std::mutex> decoder_lock(decoder_mutex_);
    if (opus_encoder_ != nullptr) esp_opus_enc_close(opus_encoder_);
    if (opus_decoder_ != nullptr) esp_opus_dec_close(opus_decoder_);
    opus_encoder_ = nullptr;
    opus_decoder_ = nullptr;
}

void AudioService::ResumeFromRadio() {
    if (!service_stopped_.load()) return;
    {
        std::unique_lock<std::mutex> decoder_lock(decoder_mutex_);
        esp_opus_dec_cfg_t dec_cfg = OPUS_DEC_CFG(codec_->output_sample_rate(), OPUS_FRAME_DURATION_MS);
        esp_opus_dec_open(&dec_cfg, sizeof(esp_opus_dec_cfg_t), &opus_decoder_);
        decoder_sample_rate_ = codec_->output_sample_rate();
        decoder_duration_ms_ = OPUS_FRAME_DURATION_MS;
        decoder_frame_size_ = decoder_sample_rate_ / 1000 * OPUS_FRAME_DURATION_MS;
        esp_opus_enc_config_t enc_cfg = AS_OPUS_ENC_CONFIG();
        esp_opus_enc_open(&enc_cfg, sizeof(esp_opus_enc_config_t), &opus_encoder_);
    }
    Start();
}
''')

print('Tool E-Pin terpasang')
