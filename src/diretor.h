#include <cstdlib>
#pragma once
#include "mesh.h"
inline float sat(float x) { return std::clamp(x, 0.f, 1.f); }
inline float sq(float x) { return x * x; }
inline float ease(float x) {
    x = sat(x);
    return x * x * (3 - 2 * x);
}
inline float move(float x, float a, float b) { return ease((x - a) / (b - a)); }
inline float longitude(float t) {
    return 26 * t - 4 * move(t, 10.25, 11.9) - 4 * move(t, 20.7, 22.3) + 1.1f * sinf(1.33f * t);
}
inline float lane(float t) {
    return 1.6f + 3.7f * move(t, 1.6f, 4.75f) - 3.35f * move(t, 6.25f, 8.7f) - 5.1f * move(t, 9.92f, 11.63f) -
           1.9f * move(t, 12.6f, 14.8f) + 3.f * move(t, 16.5f, 18.9f) + 6.4f * move(t, 20.4f, 22.25f) -
           2.9f * move(t, 24.6f, 26.7f) + .16f * sinf(2.f * t);
}
inline V pos(float t, int id = 0) {
    if (id == 3)
        return {1.3f * sinf(.78f * t + .45f), 10.3f + 1.4f * cosf(.72f * t) + 2 * move(t, 11, 14),
                longitude(t) - 26.f + 20 * move(t, 1, 9) + 7 * sinf(t * .44f) - 19 * move(t, 20, 25)};
    float atraso = id == 1   ? .42f + .1f * sinf(1.2f * t)
                   : id == 2 ? .79f + .13f * move(t, 8, 10) * move(t, 15, 13) + .13f * cosf(.8f * t)
                             : 0;
    if (id == 1) atraso -= .13f * move(t, 23, 26);
    float k = t - atraso;
    float lateral = id == 1 ? -2.8f + 2.f * sinf(.85f * k) : id == 2 ? 2.1f + 1.3f * sinf(.9f * k) : 0;
    if (k > 8.4f && k < 13) lateral *= 1 - .93f * move(k, 8.4f, 10) * move(k, 13, 11.6);
    if (k > 18.8f && k < 23.8f) lateral *= 1 - .93f * move(k, 18.8f, 20.5f) * move(k, 23.8, 22.25);
    return {std::clamp(lane(k) + lateral, -6.7f, 6.7f), 0, longitude(k)};
}
struct Cam {
    V o, d, u, v;
    float f;
    Cam(V eye, V tgt, float focal, float roll = 0) : o(eye), f(focal) {
        d = norm(tgt - eye);
        V r = norm(cross({0, 1, 0}, d)), s = cross(d, r);
        u = r * cosf(roll) + s * sinf(roll);
        v = cross(d, u);
    }
};
inline Cam tomada(float t) {
    V h = pos(t), a = pos(t, 1), b = pos(t, 2), e = pos(t, 3);
    float tremor = .003f * sinf(12.6f * t) + .0018f * sinf(22.8f * t);
    // ANGULO=1 coloca a câmera à frente do esportivo. Para comparar, use o quadro 144.
    static const int plano = []() {
        auto p = std::getenv("ANGULO");
        return p ? std::atoi(p) : 0;
    }();
    if (plano == 1) return {h + V(-4.7f, .82f, 8.95f), h + V(-.56f, 3.02f, .09f), .63f, .036f};
    if (t < 4.5f) {
        float s = move(t, -1, 5);
        return {h + V(-3.8f + 2.15f * s, 1.22f - .71f * s, 7.6f - 1.48f * s),
                h + V(-.91f + .12f * s, 1.79f - .07f * s, 0), .80f - .04f * s, .026f + tremor};
    }
    if (t < 8.5f) {
        float s = move(t, 4.2, 8.8);
        return {b + V(-4.1f + 4.7f * s, 1.45f + 2.1f * s, -6.7f - .5f * s), mix(a, b, .58f) + V(0, .86f, 0),
                .775f + .09f * s, -.028f + tremor};
    }
    if (t < 12.5f) {
        float s = move(t, 8.5, 12.5);
        return {pos(t - .17f) + V(1.5f - 3.5f * s, 2.8f - 1.4f * s, -2.4f), h + V(-.4f, .78f, 1),
                .73f + .06f * s, .055f * sinf(2.6f * (t - 9.8f)) + tremor};
    }
    if (t < 16.5f) {
        float s = move(t, 12, 17);
        return {e + V(-8.4f + 15.4f * s, 6.6f + 4.f * s, -13.f), e + V(0, -3.f - .2f * s, 2.8f), .625f,
                .105f - .24f * s + tremor};
    }
    if (t < 20) {
        float s = move(t, 16.2f, 20.45f);
        V ref = mix(a, h, s);
        return {{6.75f - 1.f * s, 1.05f + .48f * s, ref.z - 6.f + 12 * s},
                ref + V(0, .77f, 0),
                .94f - .455f * sinf(PI * s),
                -.039f + tremor};
    }
    if (t < 24) {
        float s = move(t, 19.85, 24.1f);
        return {V(-6.85f + 12.8f * s, 5.9f - 4.4f * s, a.z - 7.5f), mix(h, a, .53f) + V(0, .68f, 0),
                .77f + .09f * s, .062f * cosf(2.2f * (t - 20)) + tremor};
    }
    if (t < 28) {
        float s = move(t, 23.9, 28.1);
        return {h + V(-4.4f + 1.f * s, .67f + .45f * s, 3.75f + 4.25f * s),
                h + V(-.81f, 1.02f + .96f * s, -.22f), .79f + .1f * s, .04f - .062f * s + tremor};
    }
    float ang = PI * move(t, 28.25f, 29.27f);
    V o = V(6.4f, .65f, longitude(28.8f));
    return {o, o + V(-.29f - .66f * sinf(ang), .083f, -cosf(ang)), .68f,
            -.04f + .08f * move(t, 28.25f, 29.27f) + tremor};
}
// Ao longo da avenida, duas obras sinalizadas exigem manobras.
inline void obras(Mesh& m) {
    for (int l : {-1, 1}) {
        float z = longitude(l == 1 ? 11.64f : 22.26f);
        for (int j = 0; j < 4; j++) {
            V c(l * (1.4f + 2.f * j), .42f, z + 2.3f * j);
            m.box(c, {2, .84f, .55f}, Mat(0x9d9586, CONCRETE));
            m.box(c + V(0, .15f, 0), {2, .32f, .56f}, 0xf6890b);
            for (int k = 0; k < 4; k++) m.box(c + V(.75f - .5f * k, .15f, 0), {.25f, .32f, .57f}, 0xf5f3df);
            m.cyl(c + V(0, .4f, 0), c + V(0, .54f, 0), .084f, .084f, Mat(0xff8508, LIGHT, 1.4f));
            for (int k = 0; k < 4; k++) {
                V p = c + V(-l * .76f, -.42f, -1.55f - 1.32f * k);
                m.box(p + V(0, .032f, 0), {.46f, .064f, .46f}, 0x25241e);
                m.cyl(p, p + V(0, .73f, 0), .193f, .04f, 0xff6203);
                m.cyl(p + V(0, .33f, 0), p + V(0, .48f, 0), .129f, .098f, 0xfffbec);
            }
        }
    }
}
