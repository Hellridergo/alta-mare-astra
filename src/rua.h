#pragma once
#include "mesh.h"
#include <algorithm>
#include <cmath>

namespace avenida {
struct Via {
    Mesh& m;
    Mat asfalto{0x6e6a68, ASPHALT}, gelo{0xe4e2d4, LINE}, ouro{0xffbd1d, LINE};
    Mat sarjeta{0x97938b, CONCRETE}, guia{0xb9b2a4, CONCRETE};
    Mat aco{0x9e9c96, METAL}, zinco{0x777976, METAL}, ferro{0x363938, METAL};
    Mat placa{0x05694c}, borda{0xf9f6dc}, vinil{0x222727};
    // Retângulos em plano horizontal: cantos opostos, altura e material.
    void piso(float x, float z, float X, float Z, Mat c, float y = .006f) {
        m.quad({x, y, z}, {x, y, Z}, {X, y, Z}, {X, y, z}, c);
    }
    void fita(float x, float z, float X, float Z, float w, Mat c, float y = .006f) {
        V a{x, y, z}, b{X, y, Z}, e = norm(V{Z - z, 0, x - X}) * (w * .5f);
        m.quad(a - e, b - e, b + e, a + e, c);
    }
    void poste(float x, float z, float a, float b, float r, float R, Mat c, int n = 8, bool tampa = false) {
        m.cyl({x, a, z}, {x, b, z}, r, R, c, n, tampa);
    }
    void tampa(float x, float z) {
        poste(x, z, .001f, .005f, .39f, .39f, ferro, 18, true);
        poste(x, z, .0052f, .008f, .342f, .342f, Mat(0x504e49, METAL), 18, true);
        for (int k = -4; k <= 4; k++) {
            float t = k * .065f, h = std::sqrt(.09f - t * t);
            piso(x + t - .012f, z - h, x + t + .012f, z + h, ferro, .010f);
        }
    }
    // Meio-fio com chanfro e cantos curvos, acompanhado pela canaleta.
    void meioFio(V p, V q, V normalP, V normalQ, Mat cor) {
        V y1{0, .135f, 0}, y2{0, .16f, 0};
        m.quad(p, p + y1, q + y1, q, cor);
        V a = p + y2 + normalP * .025f, b = q + y2 + normalQ * .025f;
        m.quad(p + y1, a, b, q + y1, guia);
        m.quad(a, p + y2 + normalP * .18f, q + y2 + normalQ * .18f, b, cor);
        m.quad(p - normalP * .34f + V{0, .003f, 0}, p, q, q - normalQ * .34f + V{0, .003f, 0}, sarjeta);
    }
    void passeio(int i, float s, float z) {
        const float r = 2.5f;
        float x = s * 9.5f, a = z + 10.5f, b = z + 89.5f;
        V e{s, 0, 0};
        // Placas de concreto com juntas de dilatação e pequena diferença de tonalidade.
        int cores[] = {0xc8b9ac, 0xc3b7ab, 0xc9bdad, 0xcbbfb1, 0xc7bdaf, 0xcfc1b2};
        for (int j = 0; j < 39; j++) {
            float t = a + (b - a) * j / 39.f, u = a + (b - a) * (j + 1) / 39.f;
            meioFio({x, 0, t}, {x, 0, u}, e, e,
                    (j < 2 || j > 36) && (i + 4) % 3 == 0 ? Mat(0xb24432, CONCRETE) : guia);
            float linha[] = {9.68f, 11.9f, 13.95f, 16.f};
            for (int k = 0; k < 3; k++) {
                Mat cor(cores[((i + 4) * 5 + 27 * j + 17 * k + 13 * j * j) % 6], CONCRETE);
                piso(s * linha[k], t, s * linha[k + 1], u, cor, .16f);
            }
            piso(s * 9.68f, t, s * 16, t + .014f, Mat(0x857b74, CONCRETE), .162f);
        }
        for (float l : {11.9f, 13.95f}) piso(s * l, a, s * (l + .016f), b, Mat(0x948a80, CONCRETE), .163f);
        piso(s * 16, a, s * 91, b, guia, .16f);
        for (float d : {1.f, -1.f}) {
            float zc = d > 0 ? a : b;
            V center{s * 12, 0, zc}, n = e;
            V p = center - n * r;
            for (int k = 1; k <= 9; k++) {
                float ang = PI * .5f * k / 9;
                V n2{s * std::cos(ang), 0, d * std::sin(ang)}, q = center - n2 * r;
                meioFio(p, q, n, n2, guia);
                V up{0, .16f, 0};
                m.tri(center + up, p + n * .18f + up, q + n2 * .18f + up, Mat(0xc7b7a5, CONCRETE));
                p = q;
                n = n2;
            }
            float zt = zc - r * d;
            meioFio({12 * s, 0, zt}, {91 * s, 0, zt}, {0, 0, d}, {0, 0, d}, guia);
            piso(s * 12, zt + d * .18f, s * 91, zc, Mat(0xc7b7a5, CONCRETE), .16f);
            // Ralo pluvial e alerta tátil para travessia.
            float zp = zc + d * 3.7f;
            piso(s * 9.19f, zp - .42f, s * 9.49f, zp + .42f, ferro, .009f);
            for (int k = -5; k <= 5; k++)
                piso(s * 9.22f, zp + .071f * k - .014f, s * 9.46f, zp + .071f * k + .014f, 0x171b1b, .011f);
            piso(s * 9.7f, zc + d * .1f, s * 10.22f, zc + d * 1.74f, Mat(0xc29148, CONCRETE), .165f);
        }
    }
    void faixa(int i, float z, float s) {
        float ini = z + 8.2f, fim = z + 91.8f;
        piso(.105f * s, ini, .23f * s, fim, ouro);
        piso(7.68f * s, z + 13, 7.82f * s, z + 87, gelo);
        for (int j = 0; j < 7; ++j) {
            float t = z + 14.5f + j * 11.35f;
            piso(s * 3.8f, t, s * 3.95f, t + 3.25f, gelo);
            // Tachas refletivas junto à pintura.
            m.box({s * 3.87f, .012f, t + 7.25f}, {.095f, .024f, .105f}, gelo);
        }
        // Travessias tipo zebra das duas pistas principais.
        float t = z + (s > 0 ? 89.31f : 10.69f);
        for (int j = 0; j < 9; ++j) piso(s * (j + .27f), t - 1.49f, s * (j + .74f), t + 1.49f, gelo);
        // Completa a pista oposta na mesma extremidade do quarteirão.
        for (int j = 0; j < 9; ++j) piso(-s * (j + .27f), t - 1.49f, -s * (j + .74f), t + 1.49f, gelo);
        piso(.24f * s, t - 2.47f * s, 8.98f * s, t - 2.08f * s, gelo);
        // Seta de orientação em cada faixa.
        auto seta = [&](float x, float zz, float alt, float w) {
            piso(x - .085f * w, zz - 1.65f * s * alt, x + .085f * w, zz + .47f * s * alt, gelo);
            auto pt = [&](float a, float b) { return V{x + a * w, .006f, zz + b * alt * s}; };
            for (float k : {-1.f, 1.f})
                m.quad(pt(0, .47f), pt(.085f * k, .47f), pt(.49f * k, .05f), pt(0, 1.86f), gelo);
        };
        if ((i + 4) % 3 != 1) {
            seta(1.945f * s, t - 9 * s, 1.f, 1.f);
            seta(5.82f * s, t - 9 * s, 1.f, 1.f);
        }
        // Ciclofaixa.
        float x = 8.47f * s, zp = t - 20 * s;
        seta(x, zp + 2.3f * s, .58f, .8f);
        for (float y : {-.72f, .72f}) {
            for (int j = 0; j < 12; j++) {
                float a = j * 2 * PI / 12.f, b = (j + 1) * 2 * PI / 12.f;
                fita(x + .28f * std::cos(a), zp + y + .38f * std::sin(a), x + .28f * std::cos(b),
                     zp + y + .38f * std::sin(b), .068f, gelo);
            }
        }
        fita(x, zp - .72f * s, x - .31f, zp - .23f * s, .065f, gelo);
        fita(x - .31f, zp - .23f * s, x, zp + .72f * s, .065f, gelo);
        fita(x, zp + .72f * s, x + .3f, zp + .27f * s, .065f, gelo);
        fita(x + .3f, zp + .27f * s, x, zp - .72f * s, .065f, gelo);
        fita(x - .3f, zp - .21f * s, x + .3f, zp + .27f * s, .065f, gelo);
        // Faixas centrais e de travessia da rua transversal.
        piso(s * 9.5f, z + .1f * s, s * 91, z + .23f * s, ouro);
        piso(s * 9.5f, z - .1f * s, s * 91, z - .23f * s, ouro);
        for (int j = 0; j < 7; j++) {
            float c = s * (j + .27f);
            for (float d : {1.f, -1.f}) piso(10.3f * s, z + c * d, 13.25f * s, z + (c + .44f * s) * d, gelo);
        }
        for (int j = 0; j < 7; j++) {
            float a = (14.7f + j * 11) * s;
            for (float d : {1.f, -1.f}) piso(a, z + d * 3.66f, a + 3.2f * s, z + d * 3.8f, gelo);
        }
    }
    // Poste com luminária tipo cobra e braço em dois trechos.
    void iluminacao(float x, float z, float s) {
        poste(x, z, .16f, .81f, .18f, .147f, zinco);
        poste(x, z, .81f, 8.75f, .109f, .059f, aco);
        poste(x, z, .81f, .86f, .15f, .15f, ferro, 8, true);
        V a{x, 7.97f, z}, b{x - s * 1.65f, 8.91f, z}, c{x - s * 2.64f, 9.08f, z};
        m.cyl(a, b, .061f, .051f, aco, 7, false);
        m.cyl(b, c, .051f, .039f, aco, 7, false);
        m.cyl({x, 8.55f, z}, b, .019f, .017f, aco, 5, false);
        m.ball(c - V{s * .29f, 0, 0}, {.54f, .115f, .222f}, zinco, 9, 4);
        m.ball(c - V{s * .31f, .066f, 0}, {.373f, .089f, .16f}, Mat(0xe2e0d3), 8, 4);
        m.box({x + .108f, 1.48f, z}, {.062f, .3f, .098f}, ferro);
    }
    void hidrante(float x, float z) {
        Mat vermelho(0xd93317, METAL);
        poste(x, z, .16f, .75f, .129f, .118f, vermelho);
        poste(x, z, .162f, .252f, .165f, .165f, ferro, 10, true);
        poste(x, z, .73f, .798f, .151f, .151f, vermelho, 10, true);
        poste(x, z, .798f, .909f, .141f, .068f, vermelho);
        poste(x, z, .901f, .99f, .044f, .044f, ferro, 6, true);
        V p{x, .56f, z};
        for (V d : {V{0, 0, 1}, V{0, 0, -1}, V{x > 0 ? -1.f : 1.f, 0, 0}}) {
            m.cyl(p, p + d * .201f, .084f, .074f, vermelho, 8, true);
            m.cyl(p + d * .201f, p + d * .237f, .041f, .041f, zinco, 6, true);
        }
    }
    // Semáforo de três focos com viseiras e placa de contraste.
    void foco(float x, float z, float s, int sinal) {
        m.box({x, 5.29f, z}, {.559f, 1.287f, .049f}, ferro);
        m.box({x, 5.29f, z - s * .1f}, {.353f, 1.16f, .2f}, 0x242825);
        for (int j = 0; j < 3; j++) {
            float h = 5.68f - j * .39f;
            Mat lampada(0x121716);
            if (j == sinal) lampada = Mat(j == 2 ? 0x09ff97 : j ? 0xffaf19 : 0xff1006, LIGHT, 2.65f);
            V a{x, h, z - s * .204f};
            for (int n = 0; n < 12; n++) {
                float u = (n - 3) * PI / 6, v = (n - 2) * PI / 6;
                V p{.141f * std::cos(u), .141f * std::sin(u), 0};
                V q{.141f * std::cos(v), .141f * std::sin(v), 0};
                m.tri(a, a + p, a + q, lampada);
                if (n >= 2 && n <= 9) {
                    V off{0, 0, -s * .194f};
                    m.quad(a + p, a + p + off, a + q + off, a + q, vinil);
                }
            }
        }
    }
    void sinalizacao(float z, float s, int i) {
        float x = s * 10.48f, t = z + 10.46f * s;
        poste(x, t, .16f, 5.93f, .14f, .088f, zinco, 10, true);
        poste(x, t, .16f, 1.01f, .187f, .149f, zinco, 8, true);
        V a{x, 5.49f, t}, b{1.13f * s, 5.68f, t};
        m.cyl(a, b, .126f, .068f, zinco, 8, true);
        m.cyl({x, 4.64f, t}, {x - 1.93f * s, 5.53f, t}, .041f, .032f, zinco, 6);
        poste(x, t, 5.315f, 5.633f, .186f, .186f, zinco, 8, true);
        int fase = (i + 3) % 4;
        for (float j : {1.93f, 5.81f}) {
            m.box({s * j, 5.52f, t - s * .126f}, {.091f, .315f, .28f}, ferro);
            foco(s * j, t - .244f * s, s, fase == 3 ? 0 : 2);
        }
        // Nome da transversal na extremidade do braço.
        const char* ruas[] = {"WAVE ST", "5 ST",  "PALM AV", "8 ST",    "10 ST", "12 ST", "14 ST",
                              "BAY RD",  "18 ST", "20 ST",   "PINE ST", "24 ST", "26 ST"};
        m.box({8.07f * s, 5.43f, t - .116f * s}, {2.57f, .608f, .107f}, borda);
        m.box({8.07f * s, 5.43f, t - .18f * s}, {2.52f, .55f, .04f}, placa);
        m.text(ruas[(i + 2) % 13], {8.07f * s, 5.43f, t - .212f * s}, {s, 0, 0}, {0, 1, 0}, .329f, borda);
        m.box({x - .262f * s, 2.62f, t}, {.422f, .504f, .245f}, vinil);
        m.box({x - .262f * s, 2.62f, t - .126f * s}, {.278f, .24f, .018f}, 0x171b1c);
        m.box({x - .262f * s, 2.62f, t - .142f * s}, {.139f, .158f, .018f}, Mat(0xff5010, LIGHT, 1.44f));
        m.box({x - .2f * s, 1.19f, t}, {.118f, .25f, .16f}, 0xeeaf00);
    }
    void placaVertical(float x, float z, float s, int k) {
        poste(x, z, .16f, 3.07f, .038f, .038f, zinco, 6);
        V p{x, 2.675f, z - s * .068f}, e{s, 0, 0}, y{0, 1, 0}, f{0, 0, -s};
        if (k % 2) {
            m.box(p, {.711f, .971f, .051f}, borda);
            m.box(p + f * .027f, {.668f, .912f, .012f}, vinil);
            m.box(p + f * .035f, {.631f, .864f, .012f}, borda);
            m.text("SPEED", p + f * .045f + y * .299f, e, y, .112f, vinil);
            m.text("LIMIT", p + f * .045f + y * .129f, e, y, .112f, vinil);
            m.text("35", p + f * .045f - y * .178f, e, y, .32f, vinil);
        } else {
            auto losango = [&](V c, float r, Mat mat) {
                m.quad(c - y * r, c + e * r, c + y * r, c - e * r, mat);
            };
            losango(p, .60f, Mat(0xffc608));
            losango(p + f * .007f, .573f, vinil);
            losango(p + f * .014f, .543f, Mat(0xffc609));
            // Símbolo de travessia de pedestres.
            V q = p + f * .022f;
            auto barra = [&](float a, float b, float c, float d, float w) {
                V a1 = q + e * a + y * b, a2 = q + e * c + y * d,
                  l = norm(e * (b - d) + y * (c - a)) * (w * .5f);
                m.quad(a1 + l, a2 + l, a2 - l, a1 - l, vinil);
            };
            barra(-.041f, .258f, -.041f, .167f, .089f);
            barra(-.02f, .147f, .05f, -.062f, .105f);
            barra(.03f, -.045f, -.14f, -.244f, .063f);
            barra(.013f, -.036f, .143f, -.251f, .072f);
            barra(-.041f, .104f, -.21f, -.018f, .047f);
            barra(0, .14f, .17f, .081f, .05f);
            barra(.152f, .107f, .158f, -.03f, .05f);
            barra(-.16f, -.293f, .16f, -.293f, .029f);
        }
    }
    void banco(float x, float z, float s) {
        // Madeira sobre suportes de ferro fundido, voltada para o passeio.
        for (float d : {-.73f, .73f}) {
            V a{x, .55f, z + d}, b{x - s * .218f, .55f, z + d};
            m.box(a, {.49f, .076f, .072f}, ferro);
            m.box(a - V{0, .23f, 0}, {.114f, .425f, .083f}, ferro);
            m.box(a - V{0, .362f, 0}, {.425f, .05f, .152f}, ferro);
            m.box(b + V{0, .235f, 0}, {.062f, .547f, .072f}, ferro);
            m.box(a + V{0, .249f, 0}, {.45f, .047f, .054f}, ferro);
            m.box(a + V{s * .17f, .125f, 0}, {.043f, .26f, .048f}, ferro);
        }
        for (int j = 0; j < 4; j++) {
            m.box({x + s * (j * .103f - .108f), .616f, z}, {.091f, .057f, 1.94f}, 0x955e34);
            m.box({x - s * .165f, .676f + j * .102f, z}, {.045f, .089f, 1.94f}, 0x9e6638);
        }
    }
    void bicicletario(float x, float z, float s) {
        Mat esmalte(0x247365, METAL);
        for (int n = -1; n <= 1; n++) {
            V p{x, .773f, z + n * .879f}, d{.175f * s, 0, .254f};
            for (float k : {1.f, -1.f}) {
                V base = p + d * k - V{0, .603f, 0};
                m.cyl(base, p + d * k, .036f, .036f, esmalte, 6, false);
                m.cyl(base, base + V{0, .033f, 0}, .092f, .092f, ferro, 7, true);
            }
            V a = p + d;
            for (int j = 1; j <= 8; j++) {
                float ang = PI * j / 8.f;
                V b = p + d * std::cos(ang) + V{0, .30f * std::sin(ang), 0};
                m.cyl(a, b, .036f, .036f, esmalte, 6, false);
                a = b;
            }
        }
    }
    void mobiliario(float s, float z, int i) {
        int chave = i + 2 + (s > 0 ? 1 : 0);
        if (chave % 3 != 0) banco(s * 10.58f, z + 41.88f, s);
        if (chave % 2 == 0) bicicletario(10.67f * s, z + 61.73f, s);
        if (chave % 3 != 1) {
            // Caixa de serviços em chapa metálica, com veneziana e respiro.
            V a{10.57f * s, 1.001f, z + 14.98f};
            m.box(a - V{0, .743f, 0}, {1.03f, .22f, 1.4f}, guia);
            m.box(a, {.85f, 1.41f, 1.22f}, aco);
            m.box(a + V{0, .723f, 0}, {.96f, .063f, 1.28f}, zinco);
            for (int j = 0; j < 7; j++)
                m.box(a + V{-.433f * s, .304f + j * .039f, 0}, {.028f, .022f, .751f}, ferro);
            m.box(a + V{-.433f * s, -.09f, .356f}, {.029f, .138f, .066f}, ferro);
        }
        float t = z + 39.28f;
        // Lixeira com tambor perfurado e aro galvanizado.
        float x = s * 10.73f;
        poste(x, t, .16f, .226f, .263f, .276f, ferro, 9);
        poste(x, t, .226f, 1.044f, .31f, .34f, Mat(0x283c3b, METAL), 12, true);
        poste(x, t, 1.044f, 1.077f, .35f, .35f, zinco, 12, true);
        poste(x, t, 1.078f, 1.083f, .208f, .208f, vinil, 10, true);
        for (int j = 0; j < 12; j++) {
            V d{std::cos(j * PI / 6), 0, std::sin(j * PI / 6)};
            V p{x, 0, t};
            m.cyl(p + d * .31f + V{0, .226f, 0}, p + d * .34f + V{0, 1.044f, 0}, .011f, .011f, ferro, 4, false);
        }
    }
    void quarteirao(int i) {
        float z = i * 100.f;
        for (int j = -1; j < 9; ++j) piso(-9.5f, z + 10 * j, 9.5f, z + 10 * j + 10, asfalto, 0);
        for (int j = 0; j < 10; ++j) {
            m.box({0, .013f, z + 10.4f + 8.8f * j}, {.104f, .027f, .141f}, Mat(0xffbd19, METAL));
        }
        if ((i + 2) % 2)
            tampa(2.51f, z + 39.15f);
        else
            tampa(-5.64f, z + 27.89f);
        for (float s : {-1.f, 1.f}) {
            piso(s * 9.5f, z - 8, s * 91, z + 8, asfalto, 0);
            passeio(i, s, z);
            faixa(i, z, s);
            sinalizacao(z, s, i);
            placaVertical(s * 10.12f, z + 50 + 21 * s, s, i + 4);
            hidrante(s * 10.37f, z + 50 - 32.1f * s);
            mobiliario(s, z, i);
            for (float d : {22.f, 50.f, 78.f}) iluminacao(s * 10.11f, z + d, s);
        }
    }
};
} // namespace avenida
inline void rua(Mesh& m) {
    avenida::Via r{m};
    for (int i = -2; i <= 10; ++i) r.quarteirao(i);
    r.piso(-150, -700, 150, 1700, r.asfalto, -.025f);
}
