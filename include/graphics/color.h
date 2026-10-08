#pragma once

#include <cstdint>
#include <algorithm>

class Color
{
private:
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;

public:
    Color() : r(0), g(0), b(0), a(255) {}

    Color(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255) :
        r(red), g(green), b(blue), a(alpha) 
        {
            // clamping values between o to 255
            r = std::min<uint8_t>(255, std::max<uint8_t>(0, red));
            g = std::min<uint8_t>(255, std::max<uint8_t>(0, green));
            b = std::min<uint8_t>(255, std::max<uint8_t>(0, blue));
            a = std::min<uint8_t>(255, std::max<uint8_t>(0, alpha));
        }

    uint8_t getR() const { return r; }
    uint8_t getG() const { return g; }
    uint8_t getB() const { return b; }
    uint8_t getA() const { return a; }

    static const Color RED;
    static const Color GREEN;
    static const Color BLUE;
    static const Color YELLOW;
    static const Color WHITE;
    static const Color BLACK;
    static const Color PURPLE;
    static const Color ORANGE;
};