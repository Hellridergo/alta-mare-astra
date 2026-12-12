#pragma once
#include "luz.h"
// Pontos volumétricos: partículas de fumaça arrastadas pelos pneus.
inline void fumaca(Filme& f, int frame) {
    float t = frame / 24.f;
    Cam cam = tomada(t);
    for (float inicio : {10.33f, 20.88f}) {
        if (t < inicio || t > inicio + 2.3f) continue;
        for (int i = 0; i < 130; i++) {
            float nasceu = inicio + i * .008f, idade = t - nasceu;
            if (idade < 0 || idade > 1.25f) continue;
            V frente = norm(pos(nasceu + .01f) - pos(nasceu - .01f));
            float lado = (i % 2 ? 1 : -1) * (.82f + idade * .49f);
            V q = pos(nasceu) - frente * (1.46f - idade * 3.f) +
                  V(lado * frente.z, .15f + idade * .74f, -lado * frente.x);
            q += V(hash01(2 * i + 8) - .5f, hash01(i * 21) - .43f, hash01(i * 71) - .4f) * (.15f + idade);
            q -= cam.o;
            float z = dot(q, cam.d);
            if (z < .45f) continue;
            float scale = f.W * cam.f / z, rad = (.17f + .86f * idade) * scale;
            float px = f.W * .5f + scale * dot(q, cam.u), py = f.H * .5f - scale * dot(q, cam.v);
            float a = .132f * ease((1.25f - idade) * 1.02f) * ease((nasceu - inicio) * 4) *
                      ease((inicio + 1.06f - nasceu) * 4) * ease((z - .5f) * .62f);
            for (int y = std::max(0, int(py - rad)); y < std::min(f.H, int(py + rad + 1)); y++)
                for (int x = std::max(0, int(px - rad)); x < std::min(f.W, int(px + rad + 1)); x++) {
                    Pixel& p = f.px[f.W * y + x];
                    float d = 1 - (sq(x - px) + sq(y - py)) / sq(rad);
                    if (d > 0 && p.z > z) p.c = mix(p.c, V(.62, .60, .56), a * sq(d) * sat((p.z - z) * 2));
                }
        }
    }
}
struct Halo {
    int w, h;
    std::vector<V> a, b;
    Halo(int W, int H) : w(W / 4), h(H / 4), a(w * h), b(w * h) {}
    void blur(int rx, int ry) {
        for (int y = 0; y < h; y++) {
            V sum;
            for (int x = -rx; x <= rx; x++) sum += a[std::clamp(x, 0, w - 1) + y * w];
            for (int x = 0; x < w; x++) {
                b[x + y * w] = sum / (2 * rx + 1);
                sum += a[std::min(w - 1, x + rx + 1) + y * w] - a[std::max(0, x - rx) + y * w];
            }
        }
        for (int x = 0; x < w; x++) {
            V sum;
            for (int y = -ry; y <= ry; y++) sum += b[x + w * std::clamp(y, 0, h - 1)];
            for (int y = 0; y < h; y++) {
                a[x + w * y] = sum / (2 * ry + 1);
                sum += b[x + w * std::min(h - 1, y + ry + 1)] - b[x + w * std::max(0, y - ry)];
            }
        }
    }
    V get(int x, int y) const {
        float u = (x - 1.5f) * .25f, v = (y - 1.5f) * .25f;
        int i = std::clamp(int(u), 0, w - 2), j = std::clamp(int(v), 0, h - 2), k = i + w * j;
        return mix(mix(a[k], a[k + 1], sat(u - i)), mix(a[k + w], a[k + w + 1], sat(u - i)), sat(v - j));
    }
};
inline float tonemap(float x) {
    x = satmax(x);
    float s = sqrtf(sat(x * (2.51f * x + .03f) / (x * (2.43f * x + .59f) + .14f)));
    return s * .989f + .024f;
}
inline void revelar(Filme& f, int frame) {
    int w = f.W, h = f.H;
    fumaca(f, frame);
// Vetores de velocidade em espaço de tela, oclusão e filtro de reconstrução.
#pragma omp parallel for num_threads(4)
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int i = y * w + x;
            const Pixel& p = f.px[i];
            float dx = p.mx, dy = p.my;
            float speed = sqrtf(dx * dx + dy * dy);
            float ao = 0;
            for (int a : {4, 12, 32, 64}) {
                if (x < a || x >= w - a || y < a || y >= h - a) continue;
                float d = p.z * (1.f / w) * a;
                auto gap = [&](int j) {
                    float m = p.z - f.px[i + j].z, n = p.z - f.px[i - j].z;
                    return sat((m + n - .12f * d) / (2.f * d)) *
                           sat(1.f - (fabsf(m) + fabsf(n)) / (.62f + d * 8));
                };
                ao += gap(a) + gap(w * a) + gap(a + w * a) + gap(a - w * a);
            }
            V c = p.c;
            float strength = std::min(1.f, .045f * w / std::max(.1f, speed));
            if (speed > 1.15f) {
                int count = std::clamp(int(speed * .73f), 3, 20);
                float weight = 1, noise = hash01(i * 359 + frame * 7887);
                for (int j = 0; j < count; j++) {
                    float t = ((j + noise) / count - .5f) * strength;
                    int xx = std::clamp(int(x + .5f + dx * t), 0, w - 1),
                        yy = std::clamp(int(y + .5f + dy * t), 0, h - 1);
                    const Pixel& v = f.px[xx + w * yy];
                    if (p.id == v.id || v.z >= p.z * .991f) {
                        c += v.c;
                        weight++;
                    }
                }
                c *= 1 / weight;
            }
            c *= 1 - .59f * sat(ao * .108f);
            f.out[i] = c;
        }
    Halo pequeno(w, h);
    for (int y = 0; y < pequeno.h; y++)
        for (int x = 0; x < pequeno.w; x++) {
            V cor;
            for (int j = 0; j < 4; j++)
                for (int i = 0; i < 4; i++) {
                    V g = f.out[(4 * y + j) * w + 4 * x + i];
                    float k = std::max({g.x, g.y, g.z});
                    cor += g * (sat((k - .74f) * .67f) * .0625f);
                }
            pequeno.a[y * pequeno.w + x] = cor;
        }
    pequeno.blur(4, 2);
    pequeno.blur(4, 2);
    Halo grande = pequeno;
    int radius = std::max(3, w / 152);
    grande.blur(radius, radius / 2);
    grande.blur(radius, radius / 2);
    // Vinheta, contraste, resposta da lente, granulação fina e saída RGB.
    float fade = 1 - move(frame, 709, 720);
#pragma omp parallel for num_threads(4)
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int i = x + y * w;
            float r2 = sq(2.f * x / w - 1) + .75f * sq(2.f * y / h - 1);
            V v = f.out[i];
            if (y > 0 && y < h - 1 && x > 0 && x < w - 1) {
                V near = f.out[i + w] + f.out[i - w] + f.out[i + 1] + f.out[i - 1];
                v = mix(v, near * .25f, .48f);
            }
            v += pequeno.get(x, y) * .137f + grande.get(x, y) * .227f;
            v *= .868f * (1 - .295f * r2);
            v = v * V(1.06f, 1.f, .94f);
            V s(tonemap(v.x), tonemap(v.y), tonemap(v.z));
            float lum = dot(s, V(.25f, .63f, .12f));
            s = mix(s, V(lum, lum, lum), .12f);
            s += V(-.006f, .011f, .024f) * sat(1 - lum * 2) + V(.016f, .002f, -.014f) * lum;
            float grain = .0022f * (hash01(i + frame * 365491u) + hash01(i * 4711 + frame * 7873u) - 1);
            auto byte = [&](float a) { return (uint16_t)(65535.f * sat((a + grain) * fade)); };
            f.rgb[i * 3] = byte(s.x);
            f.rgb[i * 3 + 1] = byte(s.y);
            f.rgb[i * 3 + 2] = byte(s.z);
        }
}
