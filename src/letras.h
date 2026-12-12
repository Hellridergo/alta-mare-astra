#pragma once
#include <string>

// Fonte de placas 5 por 7, em colunas, com o bit menos significativo no topo.
// Cada retângulo contíguo vira uma única face, sem textura externa.
inline void Mesh::text(std::string s, V c, V dir, V up, float h, Mat cor) {
    static const unsigned char letras[][5] = {
        {126, 9, 9, 9, 126},   {127, 73, 73, 73, 54}, {62, 65, 65, 65, 34},   {127, 65, 65, 65, 62},
        {127, 73, 73, 73, 65}, {127, 9, 9, 9, 1},     {62, 65, 73, 73, 122},  {127, 8, 8, 8, 127},
        {0, 65, 127, 65, 0},   {32, 64, 65, 63, 1},   {127, 8, 20, 34, 65},   {127, 64, 64, 64, 64},
        {127, 2, 12, 2, 127},  {127, 4, 8, 16, 127},  {62, 65, 65, 65, 62},   {127, 9, 9, 9, 6},
        {62, 65, 81, 33, 94},  {127, 9, 25, 41, 70},  {38, 73, 73, 73, 50},   {1, 1, 127, 1, 1},
        {63, 64, 64, 64, 63},  {31, 32, 64, 32, 31},  {127, 32, 24, 32, 127}, {99, 20, 8, 20, 99},
        {3, 4, 120, 4, 3},     {97, 81, 73, 69, 67},  {62, 65, 65, 65, 62},   {0, 66, 127, 64, 0},
        {98, 81, 73, 73, 70},  {34, 65, 73, 73, 54},  {24, 20, 18, 127, 16},  {39, 69, 69, 69, 57},
        {62, 73, 73, 73, 50},  {1, 113, 9, 5, 3},     {54, 73, 73, 73, 54},   {38, 73, 73, 73, 62},
        {0, 0, 64, 0, 0},      {8, 8, 8, 8, 8}};
    V u = dir * (h / 7), v = up * (-h / 7);
    V inicio = c - u * (3.f * s.size() - .5f) - v * 3.5f;
    for (char ch : s) {
        if (ch >= 'a' && ch <= 'z') ch -= 32;
        int g = ch >= 'A' && ch <= 'Z'   ? ch - 'A'
                : ch >= '0' && ch <= '9' ? 26 + ch - '0'
                : ch == '.'              ? 36
                : ch == '-'              ? 37
                                         : -1;
        if (g >= 0) {
            int col[5];
            for (int i = 0; i < 5; ++i) col[i] = letras[g][i];
            for (int y = 0; y < 7; ++y)
                for (int x = 0; x < 5; ++x)
                    if (col[x] & (1 << y)) {
                        int w = 1, r = 1;
                        while (x + w < 5 && (col[x + w] & (1 << y))) ++w;
                        int mask = col[x];
                        for (int i = 1; i < w; ++i) mask &= col[x + i];
                        while (y + r < 7 && (mask & (1 << (y + r)))) ++r;
                        for (int i = 0; i < w; ++i) col[x + i] &= ~(((1 << r) - 1) << y);
                        V o = inicio + u * float(x) + v * float(y);
                        quad(o, o + u * w, o + u * w + v * r, o + v * r, cor);
                    }
        }
        inicio += u * 6;
    }
}
