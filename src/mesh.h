#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <string>
constexpr float PI = 3.14159265358979323846f;
struct V {
    float x, y, z;
    constexpr V(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}
    V operator+(V p) const { return {x + p.x, y + p.y, z + p.z}; }
    V operator-(V p) const { return {x - p.x, y - p.y, z - p.z}; }
    V operator-() const { return {-x, -y, -z}; }
    V operator*(float s) const { return {x * s, y * s, z * s}; }
    V operator*(V p) const { return {x * p.x, y * p.y, z * p.z}; }
    V operator/(float s) const { return *this * (1.f / s); }
    V& operator+=(V p) { return *this = *this + p; }
    V& operator-=(V p) { return *this = *this - p; }
    V& operator*=(float s) { return *this = *this * s; }
};
inline V operator*(float s, V p) { return p * s; }
inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(V v) { return std::sqrt(dot(v, v)); }
inline V norm(V v) { return v / std::sqrt(std::max(1.e-30f, dot(v, v))); }
inline V mix(V a, V b, float f) { return a + (b - a) * f; }
enum Tipo {
    MATTE,
    METAL,
    PAINT,
    GLASS,
    WINDOW,
    CHROME,
    RUBBER,
    ASPHALT,
    CONCRETE,
    LINE,
    LEAF,
    BARK,
    WALL,
    LIGHT,
    NEON,
    ROTOR
};
struct Mat {
    V albedo;
    Tipo tipo;
    float power;
    Mat(int rgb = 0xffffff, Tipo tipo = MATTE, float power = 1) : tipo(tipo), power(power) {
        V srgb = V((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255) * (1.f / 255);
        albedo = srgb * srgb;
    }
};
struct Face {
    V a, b, c, na, nb, nc;
    Mat mat;
};
struct Mesh {
    std::vector<Face> f;
    void smooth(V a, V b, V c, V na, V nb, V nc, Mat m) { f.push_back({a, b, c, na, nb, nc, m}); }
    void tri(V a, V b, V c, Mat m) {
        V n = norm(cross(b - a, c - a));
        smooth(a, b, c, n, n, n, m);
    }
    void quad(V a, V b, V c, V d, Mat m) {
        tri(a, b, c, m);
        tri(c, d, a, m);
    }
    void box(V o, V s, Mat m) {
        V x(s.x * .5f, 0, 0), y(0, s.y * .5f, 0), z(0, 0, s.z * .5f);
        for (float k : {-1.f, 1.f}) {
            V a = o + x * k, b = o + y * k, c = o + z * k;
            quad(a - y - z, a - y + z, a + y + z, a + y - z, m);
            quad(b - x - z, b - x + z, b + x + z, b + x - z, m);
            quad(c - x - y, c - x + y, c + x + y, c + x - y, m);
        }
    }
    void cyl(V a, V b, float r, float s, Mat m, int sides = 10, bool caps = true) {
        V d = norm(b - a), x = norm(cross(d, std::abs(d.x) < .8f ? V(1, 0, 0) : V(0, 1, 0))), y = cross(d, x),
          g = d * ((r - s) / std::max(1.e-6f, len(b - a)));
        V p = x;
        for (int i = 1; i <= sides; i++) {
            float ang = i * (2 * PI / sides);
            V q = x * std::cos(ang) + y * std::sin(ang), n = norm(p + g), k = norm(q + g);
            V a0 = a + p * r, a1 = a + q * r, b0 = b + p * s, b1 = b + q * s;
            smooth(a0, b0, b1, n, n, k, m);
            smooth(b1, a1, a0, k, k, n, m);
            if (caps) {
                tri(a, a0, a1, m);
                tri(b, b0, b1, m);
            }
            p = q;
        }
    }
    void ball(V o, V r, Mat m, int seg = 16, int rings = 10) {
        V inv(1.f / r.x, 1.f / r.y, 1.f / r.z);
        auto point = [](float a, float b) {
            return V(std::cos(a) * std::cos(b), std::sin(b), std::sin(a) * std::cos(b));
        };
        for (int j = 0; j < rings; j++) {
            float b = PI * (float(j) / rings - .5f), h = b + PI / rings;
            V p = point(0, b), q = point(0, h);
            for (int i = 1; i <= seg; i++) {
                float a = 2 * PI * i / seg;
                V u = point(a, b), v = point(a, h);
                smooth(o + p * r, o + q * r, o + u * r, norm(p * inv), norm(q * inv), norm(u * inv), m);
                smooth(o + u * r, o + q * r, o + v * r, norm(u * inv), norm(q * inv), norm(v * inv), m);
                p = u;
                q = v;
            }
        }
    }
    void text(std::string, V, V, V, float, Mat);
};
#include "letras.h"
