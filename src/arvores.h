#pragma once
#include "mesh.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

// Paisagismo da avenida. Cada planta nasce de uma semente estável
// para que o recorte das folhas seja idêntico nos diversos planos.
namespace jardim {
constexpr float volta = 6.28318530718f;
constexpr float ouro = 2.39996323f;
using P = V;
const P alto{0, 1, 0};
static P radial(float a) { return {std::cos(a), 0, std::sin(a)}; }
using Tinta = unsigned;
static Tinta tom(Tinta c, float k) {
    auto canal = [k](unsigned c) { return unsigned(std::min(255.f, k * (c & 255) + .5f)); };
    return (canal(c >> 16) << 16) | (canal(c >> 8) << 8) | canal(c);
}
struct Viveiro {
    Mesh& m;
    uint32_t estado;
    float r(float a = 0, float b = 1) {
        estado ^= estado << 13;
        estado ^= estado >> 17;
        estado ^= estado << 5;
        return a + (b - a) * ((estado >> 8) * (1.f / 16777216.f));
    }

    // Galhos em forma de troncos de cone, também usados nos pecíolos.
    void ramo(P a, P b, float r0, float r1, Tinta c, int n = 5) {
        P u = norm(cross(b - a, {.99f, 0, .134f})), v = norm(cross(b - a, u));
        P p = u;
        for (int i = 1; i <= n; i++) {
            float ang = i * volta / n;
            P q = u * std::cos(ang) + v * std::sin(ang);
            quad(a + p * r0, a + q * r0, b + q * r1, b + p * r1, tom(c, r(.86f, 1.08f)), BARK);
            p = q;
        }
    }

    // O caule se afina acima das raízes. Os nós são cicatrizes anulares.
    void estipe(P p, P queda, float h) {
        const int n = 10;
        P anterior[n], borda[n];
        float raio = r(.145f, .215f);
        float curvatura = r(.03f, .19f);
        int aneis = int(h * 2.7f);
        for (int j = 0; j <= aneis; j++) {
            float t = float(j) / aneis;
            float k = 1 + .81f * std::exp(-t * 33.f) - .19f * t + .19f * std::exp((t - 1) * 15);
            P centro = p + alto * (t * h) + queda * (t * (1.57f - .57f * t)) +
                       P{0, 0, curvatura * std::sin(t * volta)};
            float d = raio * k * r(.965f, 1.03f);
            Tinta cor = tom(t > .89f ? 0x77563b : 0x897562, r(.87f, 1.13f));
            for (int i = 0; i < n; i++) borda[i] = centro + radial(i * volta / n) * (d * r(.98f, 1.02f));
            if (j > 0)
                for (int i = 0; i < n; i++) {
                    int a = (i + 1) % n;
                    quad(anterior[i], anterior[a], borda[a], borda[i], tom(cor, r(.9f, 1.08f)), BARK);
                }
            for (int i = 0; i < n; i++) anterior[i] = borda[i];
        }
    }
    void quad(P a, P b, P c, P d, Tinta cor, Tipo t = LEAF) { m.quad(a, b, c, d, Mat(cor, t)); }
    void folha(P a, P b, P c, Tinta cor) { m.tri(a, b, c, Mat(cor, LEAF)); }

    // Folha pinada do coqueiro. A gravidade inclina a raque e as pontas
    // dos folíolos. As pequenas lacunas desenham a silhueta contra o céu.
    void fronde(P p, float theta, float escala, float juventude) {
        P frente = radial(theta), lado = radial(theta + volta / 4);
        float sobe = .57f + juventude * .94f;
        float arco = 1.22f - juventude * .65f;
        float proj = .79f + .26f * std::sin(juventude * volta * .73f);
        float vento = r(-.29f, .29f);
        Tinta cor = juventude < .08f   ? (r() < .48f ? 0x907039 : 0x626331)
                    : juventude > .77f ? 0x728837
                                       : (r() < .5f ? 0x506c32 : 0x465e31);
        cor = tom(cor, r(.82f, 1.14f));
        auto eixo = [&](float u) {
            return p + (frente * (u * proj) + alto * ((sobe - u * arco) * u) + lado * (vento * u * u)) * escala;
        };
        P a = eixo(0);
        for (int i = 1; i <= 9; i++) {
            P b = eixo(i / 9.f);
            P r0 = lado * ((11 - i) * .0047f), r1 = lado * ((10 - i) * .0047f);
            quad(a - r0, a + r0, b + r1, b - r1, i <= 3 ? 0x898042 : 0x667531);
            if (i <= 3) quad(a - alto * .043f, a + alto * .043f, b + alto * .024f, b - alto * .024f, 0x90854c);
            a = b;
        }
        int n = 18;
        for (int s : {-1, 1}) {
            float inicio = r(.07f, .13f);
            for (int j = 0; j < n; j++) {
                float u = inicio + (1 - inicio) * j / n, v = u + (1 - inicio) / n;
                P base = eixo(u), fim = eixo(v);
                float largura = std::pow(std::sin(2.94f * u), .69f) * r(.155f, .245f) * escala;
                P sentido = lado * (s * .86f) + frente * (.30f + .44f * u) + alto * r(-.36f, -.03f);
                P dir = sentido * largura;
                P ponta = base + dir + alto * (-.62f * largura * r(.69f, 1.15f));
                Tinta c = tom(cor, r(.77f, 1.23f));
                if (j % 3 == 0) {
                    P e = base + dir * .58f;
                    P f = e + (fim - base) * .79f;
                    quad(base, fim, f, e, c);
                    folha(e, f, ponta, tom(c, .89f));
                } else {
                    quad(base, fim, ponta + (fim - base) * .48f, ponta, c);
                }
            }
        }
    }

    void coqueiro(P p, float h, float direcao) {
        P inclinacao{direcao * r(-1.15f, .08f), 0, r(-1.05f, 1.05f)};
        P topo = p + inclinacao + alto * h;
        estipe(p, inclinacao, h);
        ramo(topo - alto * .22f, topo + alto * .44f, .17f, .08f, 0x6e7e34, 7);
        float fase = r(0, volta), escala = r(2.55f, 3.60f);
        int n = int(r(16, 20));
        for (int j = 0; j < n; j++) {
            float u = float(j) / n, ang = fase + j * ouro + r(-.17f, .17f);
            P base = topo + alto * ((u - .26f) * .56f);
            fronde(base, ang, escala * r(.87f, 1.07f), u + r(-.05f, .05f));
            ramo(topo - alto * .37f, base + radial(ang) * .27f, .085f, .053f, j < 6 ? 0x62472a : 0x758642, 3);
        }
        for (int i = 0; i < 6; i++) {
            P coco = topo + radial(i * ouro) * r(.18f, .33f) - alto * r(.10f, .42f);
            m.ball(coco, {.113f, .146f, .113f}, Mat(i % 2 ? 0x8b732a : 0x9f8f3f, LEAF), 4, 3);
        }
    }

    // Massas de folhas dos oitis e amendoeiras. A copa possui núcleos
    // escuros e brotos separados na borda para suavizar a silhueta.
    void moita(P centro, P raios, Tinta c, int brotos) {
        auto desloca = [&](P p) { return P{raios.x * p.x, raios.y * p.y, raios.z * p.z}; };
        P meio[7], cima[7], baixo[7];
        float fase = r(0, volta);
        for (int i = 0; i < 7; i++) {
            P dir = radial(fase + i * volta / 7);
            meio[i] = centro + desloca(dir * r(.81f, 1.02f) + alto * r(-.25f, .25f));
            cima[i] = centro + desloca(dir * r(.49f, .91f) + alto * r(.48f, .95f));
            baixo[i] = centro + desloca(dir * r(.5f, .8f) - alto * r(.36f, .76f));
        }
        P pico = centro + alto * raios.y;
        P base = centro - alto * (raios.y * .85f);
        for (int i = 0; i < 7; i++) {
            int j = (i + 1) % 7;
            folha(pico, cima[i], cima[j], tom(c, r(.82f, .98f)));
            quad(cima[i], meio[i], meio[j], cima[j], tom(c, r(.62f, .84f)));
            quad(meio[i], baixo[i], baixo[j], meio[j], tom(c, r(.54f, .68f)));
            folha(base, baixo[i], baixo[j], tom(c, .38f));
        }
        for (int i = 0; i < brotos; i++) {
            float a = r(0, volta);
            float v = r(-.79f, 1.f);
            P frente = radial(a), lado = radial(a + volta / 4);
            P d = frente * std::sqrt(1 - v * v) + alto * v;
            P origem = centro + desloca(d * .67f);
            P ponta = centro + desloca(d * r(1.01f, 1.28f));
            P largura = desloca(lado * r(.055f, .18f));
            P meio = (origem + ponta) * .5f;
            Tinta cor = tom(c, r(.85f, 1.22f) * (.95f + .32f * v));
            folha(origem, meio + largura, ponta, cor);
            folha(origem, meio - largura, ponta + alto * (raios.y * .11f), tom(c, 1.11f));
            folha(meio + largura, meio - largura, ponta + desloca((lado + alto) * .14f), tom(c, 1.05f));
        }
    }
    void arvore(P p, float escala) {
        P topo = p + alto * (2.1f * escala) + radial(r(0, volta)) * .25f;
        ramo(p, topo, .285f, .16f, 0x5f4d40, 9);
        Tinta c = r() < .56f ? 0x51632e : 0x465e34;
        float ang = r(0, volta);
        for (int i = 0; i < 6; i++) {
            P dir = radial(ang + ouro * i);
            P meio = topo + (dir * r(.74f, 1.48f) + alto * (i < 4 ? r(1.2f, 1.84f) : 2.5f)) * escala;
            ramo(topo - alto * .14f, meio, .128f, .071f, 0x675441);
            for (int j = 0; j < 3; j++) {
                P fim =
                    meio + (radial(ang + ouro * i + (j - 1) * 1.12f) * r(.63f, 1.13f) + alto * r(.51f, 1.56f)) *
                               escala;
                ramo(meio, fim, .07f, .024f, 0x655442, 4);
                moita(fim, P{r(.92f, 1.55f), r(.83f, 1.36f), r(1.09f, 1.68f)} * escala, tom(c, r(.9f, 1.23f)),
                      40);
            }
        }
    }

    // Floreiras baixas de concreto, com forrações e grupos de bromélias.
    void canteiro(P p, bool jardimAlto) {
        const float altura = jardimAlto ? .24f : .063f;
        float ext = jardimAlto ? 2.48f : r(.99f, 1.6f);
        Mat pedra(0xc5bfb2, CONCRETE);
        m.box(p + alto * (altura * .46f), {1.60f, altura * .89f, ext * 2}, Mat(0x544232, BARK));
        for (float s : {-1.f, 1.f}) {
            m.box(p + P{s * .80f, altura * .5f, 0}, {.087f, altura, ext * 2 + .17f}, pedra);
            m.box(p + P{0, altura * .5f, s * (ext + .04f)}, {1.6f, altura, .08f}, pedra);
        }
        p = p + alto * (altura * .91f);
        if (jardimAlto) {
            Tinta c = r() < .8f ? 0x658735 : 0x7a3140;
            for (int i = 0; i < 6; i++) {
                P base = p + P{r(-.1f, .1f), .23f, (i - 2.5f) * .79f};
                moita(base, {.77f, r(.33f, .61f), .72f}, tom(c, r(.9f, 1.16f)), 13);
            }
        }
        int n = jardimAlto ? 3 : 7;
        for (int i = 0; i < n; i++) {
            P centro = p + P{r(-.48f, .48f), jardimAlto ? .45f : 0, (i - (n - 1) * .5f) * 1.52f * ext / n};
            float tamanho = r(.29f, .67f);
            Tinta c = r() < .9f ? 0x648533 : 0x973a35;
            for (int j = 0; j < 19; j++) {
                float a = j * ouro;
                auto h = .17f + .88f * (j / 19.f);
                P d = radial(a) * ((1 - h) * tamanho * .8f);
                P w = radial(a + volta / 4) * (tamanho * .085f);
                P b = centro + d * .5f + alto * ((.26f + h * .4f) * tamanho);
                P fim = centro + d + alto * (h * tamanho * r(.76f, 1.14f));
                folha(centro, b - w, b + w, tom(c, r(.61f, .94f)));
                folha(b - w, b + w, fim, tom(c, r(.90f, 1.35f)));
            }
        }
    }
    void quadra(int numero, int lado) {
        const float locais[8] = {15, 26, 37, 44, 56, 64, 73, 85};
        float alturaMedia = r(7.f, 11.9f);
        int especie = int(r(0, 4));
        for (int i = 0; i < 8; i++) {
            P p{lado * r(12.34f, 12.72f), .161f, 100.f * numero + locais[i] + r(-1.f, 1.f)};
            bool sombra = (i + especie) % 4 == 0 || r() < .10f;
            if (sombra)
                arvore(p, r(.85f, 1.08f));
            else
                coqueiro(p, alturaMedia + r(-1.52f, 2.48f), float(lado));
            canteiro(p, (i % 3 == 0) || sombra);
        }
    }
};
} // namespace jardim

inline void arvores(Mesh& m) {
    for (int n = -2; n <= 10; n++)
        for (int lado : {-1, 1}) {
            jardim::Viveiro viveiro{m, 0xc497a013u ^ (uint32_t(2 * n + (lado > 0) + 6) * 0xa341316cu)};
            viveiro.quadra(n, lado);
        }
}
