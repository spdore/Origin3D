#pragma once
#include "format.h"
#include <algorithm>
#include <windows.h>
#include <fstream>
#include <vector>
#include <stdexcept>
inline U referenceRGB(int y, int u, int v)
{
    const int l = (y - 16) * 298;
    u -= 128;
    v -= 128;
    auto c = [](int n) { return std::clamp((n + 128) >> 8, 0, 255); };
    return c(l + 409 * v) | (c(l - 100 * u - 208 * v) << 8) | (c(l + 516 * u) << 16) | 0xff000000u;
}
inline void bitmap(const std::string &path, const U *p, int width, int height)
{
    BITMAPFILEHEADER f{};
    BITMAPINFOHEADER b{};
    f.bfType = 0x4d42;
    f.bfOffBits = sizeof(f) + sizeof(b);
    f.bfSize = f.bfOffBits + width * height * 4;
    b.biSize = sizeof(b);
    b.biWidth = width;
    b.biHeight = -height;
    b.biPlanes = 1;
    b.biBitCount = 32;
    std::ofstream out(path, std::ios::binary);
    out.write((char *)&f, sizeof(f));
    out.write((char *)&b, sizeof(b));
    std::vector<U> row(width);
    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            U v = *p++;
            row[x] = (v & 0xff00ff00) | ((v >> 16) & 255) | ((v & 255) << 16);
        }
        out.write((char *)row.data(), width * 4);
    }
    if (!out)
        throw std::runtime_error("bitmap");
}
