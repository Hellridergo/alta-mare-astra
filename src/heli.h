#pragma once
#include "mesh.h"
#include <cmath>
#include <algorithm>

// Helicóptero de patrulha. Perfis em metros medidos em seções transversais.
// A origem é o centro da cabine e +Z aponta para o nariz.
namespace patrulha_aerea {
struct Secao {
    float z, centro, largura, altura;
};
const Secao fus[] = {
    {-2.72, .265, .198, .205}, {-2.50, .218, .292, .294}, {-2.35, .169, .398, .422}, {-2.11, .111, .537, .602},
    {-1.89, .075, .646, .732}, {-1.62, .036, .738, .812}, {-1.40, .014, .804, .864}, {-1.17, .007, .855, .897},
    {-1.04, .007, .878, .907}, {-.972, .007, .885, .910}, {-.927, .007, .89, .911},  {-.70, .008, .901, .915},
    {-.43, .007, .907, .917},  {-.28, .007, .909, .917},  {-.20, .007, .910, .917},  {.09, .007, .912, .916},
    {.32, .007, .913, .915},   {.38, .007, .913, .915},   {.45, .007, .913, .915},   {.75, .006, .913, .913},
    {1.1, .002, .910, .904},   {1.40, -.016, .905, .879}, {1.51, -.035, .895, .859}, {1.57, -.047, .887, .845},
    {1.63, -.057, .879, .827}, {1.85, -.114, .844, .758}, {2.06, -.184, .795, .68},  {2.28, -.252, .72, .594},
    {2.45, -.302, .647, .519}, {2.56, -.331, .581, .461}, {2.68, -.353, .493, .401}, {2.78, -.357, .399, .334},
    {2.86, -.354, .290, .246}, {2.91, -.351, .177, .145}, {2.935, -.35, .087, .073}, {2.942, -.35, .001, .001}};
const Secao cap[] = {{-2.34, .68, .16, .10},   {-2.03, .788, .405, .217}, {-1.75, .882, .542, .297},
                     {-1.56, .898, .60, .34},  {-1.18, .94, .636, .370},  {-.83, .939, .642, .369},
                     {-.58, .919, .627, .343}, {-.27, .895, .592, .32},   {.09, .91, .543, .302},
                     {.34, .92, .48, .243},    {.55, .87, .386, .194},    {.79, .827, .268, .097},
                     {.94, .82, .14, .052}};
const Secao cauda[] = {{-7.63, .849, .055, .074}, {-7.52, .847, .106, .13},  {-7.31, .836, .126, .144},
                       {-6.60, .796, .142, .155}, {-6.47, .787, .143, .158}, {-6.34, .778, .145, .162},
                       {-6.21, .765, .146, .164}, {-5.4, .693, .156, .181},  {-4.3, .573, .184, .205},
                       {-3.02, .378, .220, .249}, {-2.42, .26, .283, .306},  {-2.12, .211, .359, .39}};
template <int N> inline V perfil(const Secao (&s)[N], float z, float ang, float lado, float relevo = 0) {
    int i = 0;
    while (i < N - 2 && z > s[i + 1].z) ++i;
    auto a = s[i], b = s[i + 1];
    float f = (z - a.z) / (b.z - a.z);
    auto lerp = [f](float p, float q) { return p + (q - p) * f; };
    float u = std::sin(ang * PI / 180), v = std::cos(ang * PI / 180);
    float gro = +s == +fus ? .315f * std::clamp((2.96f - z) * 1.3f, 0.f, 1.f) : .08f;
    return {lado * u * (1 + gro * v * v) * (lerp(a.largura, b.largura) + relevo),
            lerp(a.centro, b.centro) + v * (1 + gro * u * u) * (lerp(a.altura, b.altura) + relevo), z};
}
template <int N, int K, class Pintar>
void casca(Mesh& m, const Secao (&s)[N], const float (&graus)[K], Pintar pintar) {
    struct P {
        V v, n;
    };
    for (float lado : {-1.f, 1.f}) {
        P malha[N][K];
        for (int i = 0; i < N; ++i)
            for (int j = 0; j < K; ++j) {
                auto p = [&](int a, int b) {
                    float ang = b < 0 ? -graus[1] : b >= K ? 360 - graus[K - 2] : graus[b];
                    return perfil(s, s[std::clamp(a, 0, N - 1)].z, ang, lado);
                };
                V dz = p(i + 1, j) - p(i - 1, j), da = p(i, j + 1) - p(i, j - 1);
                malha[i][j] = {p(i, j), norm(cross(dz, da)) * lado};
            }
        for (int i = 1; i < N; ++i)
            for (int j = 1; j < K; ++j) {
                auto a = malha[i - 1][j - 1], b = malha[i][j - 1], c = malha[i][j], d = malha[i - 1][j];
                Mat cor = pintar(.5f * (s[i].z + s[i - 1].z), .5f * (graus[j] + graus[j - 1]));
                m.smooth(a.v, b.v, c.v, a.n, b.n, c.n, cor);
                m.smooth(a.v, c.v, d.v, a.n, c.n, d.n, cor);
            }
    }
}
inline void desenhar(Mesh& m, float t) {
    const Mat preto(0x191d23, PAINT), aro(0x101318, RUBBER), cristal(0x101f2c, GLASS), metal(0x464b54, METAL),
        prata(0xb8bbc2, METAL), branco(0xededeb, PAINT), ouro(0xe4ad50, PAINT), fosco(0x1c1e1f, METAL),
        aco(0x838892, METAL);
    auto tubo = [&](V a, V b, float r, Mat cor, int n = 7) { m.cyl(a, b, r, r, cor, n, false); };
    const float graus[] = {0,   2.5f, 11,  20,  30,  38,  41,  45,  52,  59,  66,  73,  80,  87,  93,  96, 99,
                           102, 105,  108, 111, 116, 120, 124, 127, 131, 138, 145, 153, 162, 171, 178, 180};
    const float comum[] = {0, 15, 30, 45, 60, 75, 90, 105, 120, 135, 150, 165, 180};
    casca(m, fus, graus, [&](float z, float a) -> Mat {
        if (z > 1.57f) {
            if (a < 2.5f || z < 1.63f) return preto;
            if (z > 2.86f && a > 75) return preto;
            if (a < 93 && z < 2.91f) return cristal;
            if (a > 102 && a < 145 && z > 2.28f && z < 2.86f) return cristal;
            if (a < 99) return aro;
        }
        if (z >= -.972f && z < 1.51f) {
            if (a >= 41 && a < 96) {
                if (z > -.927f && z < 1.40f && !(z > .32f && z < .45f) && !(z > -.28f && z < -.20f))
                    return cristal;
                return aro;
            }
            if (a < 38 && a > 11 && z > .45f && z < 1.40f) return cristal;
            if (a >= 96 && a < 99) return aro;
        }
        if (z > -1.62f && z < 1.57f && a >= 99 && a < 124) return branco;
        if (a >= 124 && a < 127 && z > -2.35f && z < 1.57f) return ouro;
        if (a >= 127 && a < 131 && z > -2.35f && z < 1.57f) return branco;
        return preto;
    });
    casca(m, cap, comum, [&](float z, float a) { return (z < -.27f && a < 96) ? branco : preto; });
    casca(m, cauda, comum, [&](float z, float) {
        return (z < -6.47f && z > -6.60f) || (z < -6.21f && z > -6.34f) ? branco : preto;
    });
    // Portas, rebites, emblemas, janelas e entradas de ar.
    for (float l : {-1.f, 1.f}) {
        auto ponto = [&](float z, float a) { return perfil(fus, z, a, l, .008f); };
        for (float z : {-1.04f, .38f, 1.51f}) {
            for (int j = 4; j < 26; ++j) tubo(ponto(z, graus[j]), ponto(z, graus[j + 1]), .008f, aro, 4);
            for (float a : {66.f, 106.f}) {
                m.box(ponto(z, a), {.037f, .080f, .064f}, metal);
                m.box(ponto(z, a) + V{l * .016f, 0, 0}, {.019f, .089f, .020f}, aco);
            }
        }
        for (float z : {-.78f, .59f}) {
            V b = ponto(z, 95);
            m.box(b, {.059f, .056f, .208f}, preto);
            m.box(b + V{l * .027f, 0, 0}, {.036f, .028f, .154f}, prata);
        }
        // Letras curvadas junto ao chapeamento.
        const int glifos[][7] = {{30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 17, 17, 14},
                                 {16, 16, 16, 16, 16, 16, 31}, {31, 4, 4, 4, 4, 4, 31},
                                 {14, 17, 16, 16, 16, 17, 14}, {31, 16, 16, 30, 16, 16, 31}};
        for (int letra = 0; letra < 6; ++letra)
            for (int j = 0; j < 7; ++j)
                for (int i = 0; i < 5; ++i)
                    if (glifos[letra][j] & (16 >> i)) {
                        float z = -.104f + l * (letra * 6 + i - 17.5f) * .043f;
                        float a = 103 + j * 2.12f;
                        m.quad(ponto(z, a), ponto(z + .044f * l, a), ponto(z + .044f * l, a + 2.17f),
                               ponto(z, a + 2.17f), preto);
                    }
        for (int i = 0; i < 12; ++i) {
            auto ponta = [&](int k) {
                float f = k * PI / 6, r = k % 2 ? .078f : .184f;
                return ponto(1.127f + r * std::sin(f), 111 + r * 51.f * std::cos(f));
            };
            m.tri(ponto(1.127f, 111), ponta(i), ponta(i + 1), i % 2 ? ouro : Mat(0x8b6a30, METAL));
        }
        m.ball(ponto(1.127f, 111), {.019, .061, .061}, Mat(0x283852, PAINT), 10, 5);
        m.text("27", {l * .163f, .686f, -5.41f}, {0, 0, l}, {0, 1, 0}, .195f, branco);
        for (float z = -1.50f; z < -.74f; z += .082f) {
            V a = perfil(cap, z, 48, l, .012f), b = perfil(cap, z + .045f, 48, l, .012f);
            V c = perfil(cap, z + .045f, 86, l, .012f), d = perfil(cap, z, 86, l, .012f);
            m.quad(a, b, c, d, aro);
            tubo(a, d, .008f, aco, 4);
        }
        m.ball({l * .498f, .992f, -.478f}, {.14f, .141f, .286f}, metal, 12, 6);
        m.ball({l * .53f, 1.002f, -.434f}, {.119f, .115f, .273f}, aro, 12, 6);
        V escape{l * .368f, .988f, -1.56f}, u{l * .25f, .14f, -.77f};
        m.cyl(escape, escape + u, .155f, .123f, metal, 14, false);
        m.cyl(escape + u * .87f, escape + u, .129f, .127f, aco, 14, false);
        m.cyl(escape + u * .93f, escape + u * .99f, .121f, .121f, aro, 14);
        // Patins longitudinais com calços de desgaste e estribos.
        V pontos[] = {{l * 1.03f, -1.45f, -1.93f},
                      {l * 1.03f, -1.45f, 1.89f},
                      {l * 1.03f, -1.421f, 2.016f},
                      {l * 1.03f, -1.35f, 2.17f},
                      {l * 1.03f, -1.23f, 2.294f}};
        for (int j = 0; j < 4; ++j) tubo(pontos[j], pontos[j + 1], .064f, preto, 10);
        m.ball(pontos[4], {.063f, .064f, .064f}, metal, 8, 4);
        for (float z : {-1.08f, 1.134f}) {
            V a{l * 1.03f, -1.45f, z}, b{l * .868f, -.974f, z - .04f}, c{l * .47f, -.670f, z - .074f};
            tubo(a, b, .061f, metal);
            tubo(b, c, .067f, metal);
            tubo(a - V{0, 0, .12f}, a + V{0, 0, .12f}, .077f, aco);
            tubo(a + V{0, 0, .18f}, a + V{0, 0, .34f}, .066f, branco);
            m.box({l * 1.03f, -1.513f, z}, {.108f, .016f, .33f}, metal);
        }
        tubo({l * .907f, -1.061f, -1.09f}, {l * .907f, -1.061f, 1.12f}, .031f, metal);
        tubo({0, -.99f, -.83f}, {l * .91f, -1.063f, -.89f}, .027f, metal);
        // Plano horizontal de cauda.
        V a{0, .754f, -6.06f}, b{0, .754f, -5.36f}, c{l * 1.245f, .801f, -5.63f}, d{l * 1.245f, .801f, -6.09f};
        V h{0, .055f, 0};
        m.quad(a, b, c, d, preto);
        m.quad(a + h, b + h, c + h, d + h, branco);
        m.quad(a, d, d + h, a + h, metal);
        m.quad(b, c, c + h, b + h, preto);
        m.quad(c, d, d + h, c + h, branco);
        m.ball(c + h * .62f, {.045f, .049f, .08f}, Mat(l < 0 ? 0xff1a0a : 0x24fa9b, LIGHT, 2), 8, 5);
        // Antenas atrás da cabine.
        tubo({l * .17f, -.64f, -1.573f}, {l * .227f, -1.289f, -1.883f}, .012f, metal, 5);
    }
    // Deriva afilada, friso pintado e sapata de proteção.
    auto faixa = [&](float y, float z, float w, float y2, float z2, float w2, Mat cor) {
        for (float s : {-1.f, 1.f}) {
            V a{s * .044f, y, z}, b{s * .044f, y, z + w}, c{s * .044f, y2, z2 + w2}, d{s * .044f, y2, z2};
            m.quad(a, b, c, d, cor);
            V delta{-.088f * s, 0, 0};
            if (s > 0) {
                m.quad(a, a + delta, d + delta, d, cor);
                m.quad(b, b + delta, c + delta, c, cor);
            }
        }
    };
    faixa(-.29f, -7.05f, .376f, .75f, -7.61f, .91f, preto);
    faixa(.75f, -7.61f, .91f, 1.01f, -7.69f, .95f, preto);
    faixa(1.01f, -7.69f, .95f, 1.85f, -7.936f, .586f, branco);
    faixa(1.85f, -7.936f, .586f, 2.07f, -8.002f, .491f, preto);
    faixa(2.07f, -8.002f, .491f, 2.14f, -8.02f, .47f, ouro);
    m.ball({0, 2.17f, -7.78f}, {.056f, .067f, .066f},
           Mat(0xff2211, LIGHT, std::fmod(t, 1.2f) < .10f ? 5.f : .2f), 8, 5);
    tubo({0, -.27f, -6.99f}, {0, -.42f, -7.762f}, .018f, metal);
    tubo({0, .10f, -7.162f}, {0, -.42f, -7.762f}, .014f, metal);
    tubo({0, .666f, -3.20f}, {0, 1.043f, -6.82f}, .042f, preto);
    // Mastro e articulações do rotor principal.
    auto cilindro = [&](float y0, float y1, float r, float r2, Mat cor) {
        m.cyl({0, y0, -.21f}, {0, y1, -.21f}, r, r2, cor, 16);
    };
    cilindro(1.08f, 1.33f, .408f, .29f, preto);
    cilindro(1.33f, 1.437f, .197f, .170f, metal);
    cilindro(1.437f, 1.909f, .092f, .092f, aco);
    cilindro(1.485f, 1.553f, .229f, .228f, metal);
    cilindro(1.745f, 1.889f, .185f, .185f, metal);
    cilindro(1.889f, 1.962f, .137f, .072f, prata);
    for (int i = 0; i < 4; ++i) {
        float a = t * (395.f / 60) * 2 * PI + i * PI * .5f;
        auto r = [&](float raio, float altura, float lateral) {
            return V{raio * std::sin(a) + lateral * std::cos(a), altura,
                     -.21f + raio * std::cos(a) - lateral * std::sin(a)};
        };
        tubo(r(.14f, 1.504f, .115f), r(.427f, 1.81f, .09f), .022f, prata);
        tubo(r(.123f, 1.82f, 0), r(.695f, 1.82f, 0), .064f, metal);
        tubo(r(.335f, 1.82f, 0), r(.447f, 1.82f, 0), .088f, aco);
        auto pa = [&](float x, float z) {
            return r(x, 1.81f + .024f * x + .14f * z, z - .17f * std::max(0.f, x - 4.95f));
        };
        auto faixaPa = [&](float u, float v, int cor) {
            m.quad(pa(u, -.14f), pa(v, -.14f), pa(v, .135f), pa(u, .135f), Mat(cor, ROTOR));
        };
        faixaPa(.61f, 4.895f, 0x292e35);
        faixaPa(4.895f, 4.99f, 0xccccbf);
        faixaPa(4.99f, 5.17f, 0x252933);
        faixaPa(5.17f, 5.35f, 0xe8b44f);
    }
    // Rotor antitorque bipá.
    m.cyl({-.365f, .836f, -7.31f}, {.179f, .836f, -7.31f}, .078f, .098f, metal, 10);
    m.ball({-.347f, .836f, -7.31f}, {.071f, .11f, .11f}, aco, 10, 6);
    for (int i = 0; i < 2; ++i) {
        float a = t * (2120.f / 60) * 2 * PI + i * PI;
        auto p = [&](float r, float s) {
            return V{-.338f + .22f * s, .836f + std::cos(a) * r + std::sin(a) * s,
                     -7.31f + std::sin(a) * r - std::cos(a) * s};
        };
        for (int j = 0; j < 3; ++j) {
            float d[] = {.073f, .739f, .85f, .982f};
            m.quad(p(d[j], -.074f), p(d[j], .087f), p(d[j + 1], .087f), p(d[j + 1], -.074f),
                   Mat(j == 0   ? 0x262929
                       : j == 1 ? 0xeeeedd
                                : 0xc32108,
                       ROTOR));
        }
    }
    // Holofote articulado e câmera de observação inferior.
    m.box({.36f, -.83f, 1.63f}, {.24f, .29f, .28f}, preto);
    m.ball({.36f, -1.03f, 1.63f}, {.218f, .203f, .218f}, metal, 14, 8);
    V centro{.36f, -1.03f, 1.63f};
    V direcao = norm(V{.31f * std::sin(.92f * t), -.59f + .12f * std::sin(1.42f * t), .84f});
    m.cyl(centro, centro + direcao * .257f, .19f, .167f, preto, 16);
    m.cyl(centro + direcao * .23f, centro + direcao * .264f, .174f, .171f, aco, 18);
    m.cyl(centro + direcao * .26f, centro + direcao * .269f, .141f, .141f, Mat(0xfff3d6, LIGHT, 2.6f), 18);
    m.cyl({-.321f, -.70f, 2.056f}, {-.321f, -.976f, 2.056f}, .141f, .162f, metal, 12);
    m.ball({-.321f, -1.052f, 2.056f}, {.199f, .204f, .198f}, preto, 14, 8);
    m.cyl({-.321f, -1.070f, 2.172f}, {-.321f, -1.135f, 2.224f}, .101f, .10f, aro, 12);
    m.cyl({-.321f, -1.084f, 2.173f}, {-.321f, -1.143f, 2.229f}, .083f, .082f, cristal, 12);
}
} // namespace patrulha_aerea
inline void heli(Mesh& m, float t) { patrulha_aerea::desenhar(m, t); }
