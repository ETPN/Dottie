#pragma once

#include <cstdint>

namespace Pins {
// 1.28" 240x240 GC9A01 Display (4-wire VSPI)
constexpr uint8_t TFT_SCK  = 18;
constexpr uint8_t TFT_MOSI = 23;
constexpr uint8_t TFT_CS   = 5;
constexpr uint8_t TFT_DC   = 27;
constexpr uint8_t TFT_RST  = 26;
constexpr uint8_t TFT_BLK  = 32;

// IMU I2C
constexpr uint8_t I2C_SDA  = 21;
constexpr uint8_t I2C_SCL  = 22;

// GPS UART2
constexpr uint8_t GPS_RX   = 16;
constexpr uint8_t GPS_TX   = 17;

// Analog Microphone (ADC1 only; never ADC2)
constexpr uint8_t MIC_ADC  = 34;

// Passive Buzzer (LEDC PWM)
constexpr uint8_t BUZZER_PWM = 25;

// Mode / Calibration Button (INPUT_PULLUP)
constexpr uint8_t MODE_BTN = 14;

// MicroSD Card Module (dedicated HSPI; wire VCC to 5V/VIN on 5V-regulated modules like WWZMDiB)
constexpr uint8_t SD_SCK  = 33;
constexpr uint8_t SD_MISO = 19;
constexpr uint8_t SD_MOSI = 13;
constexpr uint8_t SD_CS   = 4;
}  // namespace Pins
