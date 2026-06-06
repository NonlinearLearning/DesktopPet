/**
 * @file OledDriver.hpp
 * @brief 简化 OLED 位图驱动。
 */
#pragma once

#include <cstddef>
#include <cstdint>

#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "../src/i2c_soft.hpp"

namespace Drivers
{

    struct OledGlyphEntry {
        char Character;
        std::uint8_t Data[5];
    };

    static const OledGlyphEntry kOledGlyphs[] = {
        {' ', {0x00, 0x00, 0x00, 0x00, 0x00}},
        {':', {0x00, 0x36, 0x36, 0x00, 0x00}},
        {'0', {0x3E, 0x51, 0x49, 0x45, 0x3E}},
        {'1', {0x00, 0x42, 0x7F, 0x40, 0x00}},
        {'2', {0x42, 0x61, 0x51, 0x49, 0x46}},
        {'3', {0x21, 0x41, 0x45, 0x4B, 0x31}},
        {'4', {0x18, 0x14, 0x12, 0x7F, 0x10}},
        {'5', {0x27, 0x45, 0x45, 0x45, 0x39}},
        {'6', {0x3C, 0x4A, 0x49, 0x49, 0x30}},
        {'7', {0x01, 0x71, 0x09, 0x05, 0x03}},
        {'8', {0x36, 0x49, 0x49, 0x49, 0x36}},
        {'9', {0x06, 0x49, 0x49, 0x29, 0x1E}},
        {'A', {0x7E, 0x11, 0x11, 0x11, 0x7E}},
        {'C', {0x3E, 0x41, 0x41, 0x41, 0x22}},
        {'E', {0x7F, 0x49, 0x49, 0x49, 0x41}},
        {'G', {0x3E, 0x41, 0x49, 0x49, 0x7A}},
        {'H', {0x7F, 0x08, 0x08, 0x08, 0x7F}},
        {'I', {0x00, 0x41, 0x7F, 0x41, 0x00}},
        {'N', {0x7F, 0x04, 0x08, 0x10, 0x7F}},
        {'O', {0x3E, 0x41, 0x41, 0x41, 0x3E}},
        {'P', {0x7F, 0x09, 0x09, 0x09, 0x06}},
        {'R', {0x7F, 0x09, 0x19, 0x29, 0x46}},
        {'W', {0x7F, 0x20, 0x18, 0x20, 0x7F}},
    };

    class OledDriver
    {
    public:
        static const std::uint8_t Width  = 128U;
        static const std::uint8_t Height = 64U;

        OledDriver();

        void Initialize();
        void Clear();
        void Update();

        void DrawPixel(std::uint8_t x, std::uint8_t y, bool on = true);
        void DrawLine(std::uint8_t x0, std::uint8_t y0, std::uint8_t x1, std::uint8_t y1);
        void DrawRect(std::uint8_t x, std::uint8_t y, std::uint8_t width, std::uint8_t height);
        void FillRect(std::uint8_t x, std::uint8_t y, std::uint8_t width, std::uint8_t height);
        void DrawCircle(std::uint8_t cx, std::uint8_t cy, std::uint8_t radius);
        void DrawBitmap(std::uint8_t x,
                        std::uint8_t y,
                        std::uint8_t width,
                        std::uint8_t height,
                        const std::uint8_t *bitmap);
        void DrawText(std::uint8_t x, std::uint8_t y, const char *text);
        void DrawUnsigned(std::uint8_t x, std::uint8_t y, std::uint16_t value, std::uint8_t digits);

    private:
        std::uint8_t Buffer[8][Width];
        Kernel::I2CSoft I2C;

        void WriteCommand(std::uint8_t command);
        void WriteData(std::uint8_t data);
        void DrawGlyph(std::uint8_t x, std::uint8_t y, char character);
        const std::uint8_t *FindGlyph(char character) const;
        static Kernel::I2CBus CreateBus();
    };

    inline OledDriver::OledDriver()
        : Buffer{},
          I2C(CreateBus())
    {
    }

    inline Kernel::I2CBus OledDriver::CreateBus()
    {
        Kernel::I2CBus bus = {};
        bus.SCLPort = GPIOB;
        bus.SCLPin = GPIO_Pin_8;
        bus.SDAPort = GPIOB;
        bus.SDAPin = GPIO_Pin_9;
        bus.DelayCycles = 2U;
        return bus;
    }

    inline void OledDriver::Initialize()
    {
        for (std::uint32_t outer = 0U; outer < 1000U; ++outer) {
            for (std::uint32_t inner = 0U; inner < 1000U; ++inner) {
                __asm volatile("nop");
            }
        }

        I2C.Initialize();

        WriteCommand(0xAE);
        WriteCommand(0xD5);
        WriteCommand(0x80);
        WriteCommand(0xA8);
        WriteCommand(0x3F);
        WriteCommand(0xD3);
        WriteCommand(0x00);
        WriteCommand(0x40);
        WriteCommand(0xA1);
        WriteCommand(0xC8);
        WriteCommand(0xDA);
        WriteCommand(0x12);
        WriteCommand(0x81);
        WriteCommand(0xCF);
        WriteCommand(0xD9);
        WriteCommand(0xF1);
        WriteCommand(0xDB);
        WriteCommand(0x30);
        WriteCommand(0xA4);
        WriteCommand(0xA6);
        WriteCommand(0x8D);
        WriteCommand(0x14);
        WriteCommand(0xAF);

        Clear();
        Update();
    }

    inline void OledDriver::Clear()
    {
        for (std::uint8_t page = 0U; page < 8U; ++page) {
            for (std::uint8_t column = 0U; column < Width; ++column) {
                Buffer[page][column] = 0U;
            }
        }
    }

    inline void OledDriver::Update()
    {
        for (std::uint8_t page = 0U; page < 8U; ++page) {
            const std::uint8_t columnOffset = 2U;

            WriteCommand(static_cast<std::uint8_t>(0xB0U + page));
            WriteCommand(static_cast<std::uint8_t>(0x10U | ((columnOffset & 0xF0U) >> 4U)));
            WriteCommand(static_cast<std::uint8_t>(0x00U | (columnOffset & 0x0FU)));

            I2C.Start();
            I2C.WriteByte(0x78);
            I2C.WriteByte(0x40);
            for (std::uint8_t column = 0U; column < Width; ++column) {
                I2C.WriteByte(Buffer[page][column]);
            }
            I2C.Stop();
        }
    }

    inline void OledDriver::DrawPixel(std::uint8_t x, std::uint8_t y, bool on)
    {
        if (x >= Width || y >= Height) {
            return;
        }

        const std::uint8_t page = static_cast<std::uint8_t>(y / 8U);
        const std::uint8_t bit  = static_cast<std::uint8_t>(y % 8U);

        if (on) {
            Buffer[page][x] = static_cast<std::uint8_t>(Buffer[page][x] | (1U << bit));
        } else {
            Buffer[page][x] = static_cast<std::uint8_t>(Buffer[page][x] & ~(1U << bit));
        }
    }

    inline void OledDriver::DrawLine(std::uint8_t x0, std::uint8_t y0, std::uint8_t x1, std::uint8_t y1)
    {
        int dx    = static_cast<int>(x1) - static_cast<int>(x0);
        int dy    = static_cast<int>(y1) - static_cast<int>(y0);
        int stepX = (dx >= 0) ? 1 : -1;
        int stepY = (dy >= 0) ? 1 : -1;

        dx = (dx >= 0) ? dx : -dx;
        dy = (dy >= 0) ? dy : -dy;

        int error    = dx - dy;
        int currentX = x0;
        int currentY = y0;

        while (1) {
            DrawPixel(static_cast<std::uint8_t>(currentX), static_cast<std::uint8_t>(currentY));
            if (currentX == x1 && currentY == y1) {
                return;
            }

            const int twiceError = error * 2;
            if (twiceError > -dy) {
                error -= dy;
                currentX += stepX;
            }
            if (twiceError < dx) {
                error += dx;
                currentY += stepY;
            }
        }
    }

    inline void OledDriver::DrawRect(std::uint8_t x, std::uint8_t y, std::uint8_t width, std::uint8_t height)
    {
        if (width == 0U || height == 0U) {
            return;
        }

        DrawLine(x, y, static_cast<std::uint8_t>(x + width - 1U), y);
        DrawLine(x, static_cast<std::uint8_t>(y + height - 1U), static_cast<std::uint8_t>(x + width - 1U),
                 static_cast<std::uint8_t>(y + height - 1U));
        DrawLine(x, y, x, static_cast<std::uint8_t>(y + height - 1U));
        DrawLine(static_cast<std::uint8_t>(x + width - 1U), y, static_cast<std::uint8_t>(x + width - 1U),
                 static_cast<std::uint8_t>(y + height - 1U));
    }

    inline void OledDriver::FillRect(std::uint8_t x, std::uint8_t y, std::uint8_t width, std::uint8_t height)
    {
        for (std::uint8_t row = 0U; row < height; ++row) {
            for (std::uint8_t column = 0U; column < width; ++column) {
                DrawPixel(static_cast<std::uint8_t>(x + column), static_cast<std::uint8_t>(y + row));
            }
        }
    }

    inline void OledDriver::DrawCircle(std::uint8_t cx, std::uint8_t cy, std::uint8_t radius)
    {
        int x     = radius;
        int y     = 0;
        int error = 1 - static_cast<int>(radius);

        while (x >= y) {
            DrawPixel(static_cast<std::uint8_t>(cx + x), static_cast<std::uint8_t>(cy + y));
            DrawPixel(static_cast<std::uint8_t>(cx + y), static_cast<std::uint8_t>(cy + x));
            DrawPixel(static_cast<std::uint8_t>(cx - y), static_cast<std::uint8_t>(cy + x));
            DrawPixel(static_cast<std::uint8_t>(cx - x), static_cast<std::uint8_t>(cy + y));
            DrawPixel(static_cast<std::uint8_t>(cx - x), static_cast<std::uint8_t>(cy - y));
            DrawPixel(static_cast<std::uint8_t>(cx - y), static_cast<std::uint8_t>(cy - x));
            DrawPixel(static_cast<std::uint8_t>(cx + y), static_cast<std::uint8_t>(cy - x));
            DrawPixel(static_cast<std::uint8_t>(cx + x), static_cast<std::uint8_t>(cy - y));

            ++y;
            if (error < 0) {
                error += 2 * y + 1;
            } else {
                --x;
                error += 2 * (y - x) + 1;
            }
        }
    }

    inline void OledDriver::DrawBitmap(std::uint8_t x,
                                       std::uint8_t y,
                                       std::uint8_t width,
                                       std::uint8_t height,
                                       const std::uint8_t *bitmap)
    {
        if (bitmap == nullptr || width == 0U || height == 0U) {
            return;
        }

        const std::uint8_t pageCount = static_cast<std::uint8_t>((height + 7U) / 8U);

        for (std::uint8_t column = 0U; column < width; ++column) {
            for (std::uint8_t page = 0U; page < pageCount; ++page) {
                const std::uint8_t bits = bitmap[static_cast<std::size_t>(page) * width + column];
                for (std::uint8_t bit = 0U; bit < 8U; ++bit) {
                    const std::uint8_t pixelY = static_cast<std::uint8_t>(y + page * 8U + bit);
                    if (pixelY >= static_cast<std::uint8_t>(y + height)) {
                        break;
                    }

                    DrawPixel(static_cast<std::uint8_t>(x + column),
                              pixelY,
                              (bits & (1U << bit)) != 0U);
                }
            }
        }
    }

    inline void OledDriver::DrawText(std::uint8_t x, std::uint8_t y, const char *text)
    {
        if (text == nullptr) {
            return;
        }

        while (*text != '\0') {
            DrawGlyph(x, y, *text);
            x = static_cast<std::uint8_t>(x + 6U);
            ++text;
        }
    }

    inline void OledDriver::DrawUnsigned(std::uint8_t x, std::uint8_t y, std::uint16_t value, std::uint8_t digits)
    {
        char text[6];
        for (int index = 4; index >= 0; --index) {
            text[index] = static_cast<char>('0' + (value % 10U));
            value       = static_cast<std::uint16_t>(value / 10U);
        }
        text[5] = '\0';

        const std::uint8_t start = static_cast<std::uint8_t>(5U - digits);
        DrawText(x, y, &text[start]);
    }

    inline void OledDriver::WriteCommand(std::uint8_t command)
    {
        I2C.Start();
        I2C.WriteByte(0x78);
        I2C.WriteByte(0x00);
        I2C.WriteByte(command);
        I2C.Stop();
    }

    inline void OledDriver::WriteData(std::uint8_t data)
    {
        I2C.Start();
        I2C.WriteByte(0x78);
        I2C.WriteByte(0x40);
        I2C.WriteByte(data);
        I2C.Stop();
    }

    inline void OledDriver::DrawGlyph(std::uint8_t x, std::uint8_t y, char character)
    {
        const std::uint8_t *glyph = FindGlyph(character);
        if (glyph == nullptr) {
            glyph = FindGlyph(' ');
        }

        for (std::uint8_t column = 0U; column < 5U; ++column) {
            const std::uint8_t bits = glyph[column];
            for (std::uint8_t row = 0U; row < 7U; ++row) {
                if ((bits & (1U << row)) != 0U) {
                    DrawPixel(static_cast<std::uint8_t>(x + column), static_cast<std::uint8_t>(y + row));
                }
            }
        }
    }

    inline const std::uint8_t *OledDriver::FindGlyph(char character) const
    {
        for (std::size_t index = 0U; index < (sizeof(kOledGlyphs) / sizeof(kOledGlyphs[0])); ++index) {
            if (kOledGlyphs[index].Character == character) {
                return kOledGlyphs[index].Data;
            }
        }

        return nullptr;
    }
}
