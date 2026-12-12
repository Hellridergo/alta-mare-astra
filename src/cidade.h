#pragma once
#include "mesh.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

// Unidades em metros. Cada fachada tem sua própria origem e dois eixos
// horizontais (ao longo da parede e para fora da parede).
namespace orla {
struct Sorte {
    std::uint32_t s;
    float num() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return (s >> 8) * (1.f / 16777216.f);
    }
    int indice(int n) { return int(n * num()); }
    float entre(float a, float b) { return a + (b - a) * num(); }
};
constexpr const char* lojas[] = {"FLORE",   "FARMACIA",  "OCEAN CLUB", "SUNSET",  "BAKERY",  "SURF SHOP",
                                 "BIJOU",   "MARINA",    "CAFE",       "SOLAR",   "PLAYA",   "RIO BAR",
                                 "LA LUNA", "CAFETERIA", "BRISA",      "AMELIA",  "DEL SOL", "VISTA",
                                 "ARENA",   "NEMO",      "AZUL",       "ATELIER", "ASTRO"};
constexpr const char* hoteis[] = {"THE TIDES", "AMARAL",  "MARE",   "SAN MARCO",     "ISLA",
                                  "LA PALMA",  "LAGUNA",  "ALTO",   "ATLANTIC",      "SEASIDE",
                                  "RIVIERA",   "FONTANA", "PALACE", "VILLA DEL MAR", "CORAL"};

const int tintas[] = {0xefe9db, 0xe5dfce, 0xe0e3da, 0xe3d0bd, 0xd5d3d0,
                      0xebe6d8, 0xd3e0df, 0xf0eddc, 0xede2d4, 0xdddcda};
const int detalhes[] = {0x427976, 0x975444, 0xb28e69, 0x405161, 0x5d888d,
                        0x978070, 0x789390, 0x7f8c90, 0x607481, 0x92624b};
const int toldos[] = {0x204244, 0x892e28, 0x184d60, 0xa66834, 0x263341,
                      0xd7c09b, 0x337b79, 0x96412d, 0x354a34, 0x353637};
const V cima(0, 1, 0);
inline Mat janela(Sorte& s, bool tropical) {
    const int comum[] = {0x3c484f, 0x414953, 0x28363d, 0x697078, 0x323e41,
                         0x728187, 0x19272e, 0x253134, 0x4f5956, 0x354450};
    const int verde[] = {0x274952, 0x3f6266, 0x355960, 0x315456, 0x45656b,
                         0x284043, 0x406069, 0x203943, 0x44636a, 0x395b64};
    return Mat((tropical ? verde : comum)[s.indice(10)], WINDOW);
}
struct Fachada {
    Mesh& m;
    V o, n, u;
    float larg;
    Fachada(Mesh& malha, V origem, V normal, float largura)
        : m(malha), o(origem), n(normal), u(cross(n, cima)), larg(largura) {}
    V p(float a, float y, float d) const { return o + u * a + cima * y + n * d; }
    void painel(float a, float y, float d, float w, float h, Mat cor) const {
        V v = p(a - .5f * w, y - .5f * h, d);
        m.quad(v, v + u * w, v + u * w + cima * h, v + cima * h, cor);
    }
    // Cornija, marquise ou pilar, sem o fundo embutido na fachada.
    void bloco(float a, float y, float w, float h, float d, Mat cor, float base = 0) const {
        V A = p(a - .5f * w, y - .5f * h, d), B = A + u * w, C = B + cima * h, D = A + cima * h;
        V interno = n * (base - d);
        m.quad(A, B, C, D, cor);
        m.quad(A, D, D + interno, A + interno, cor);
        m.quad(B, B + interno, C + interno, C, cor);
        m.quad(A, A + interno, B + interno, B, cor);
        m.quad(D, C, C + interno, D + interno, cor);
    }
    void nome(const char* s, float a, float y, float d, float alt, Mat cor) const {
        m.text(s, p(a, y, d), u, cima, alt, cor);
    }
    void farmacia(float a, float w) const {
        // A faixa verde vira a esquina e a cruz fica visível ao longo da via.
        Mat lima(0x9fb943), tinta(0x20483c);
        bloco(a, 4.22f, w + .27f, 1.04f, .66f, lima);
        painel(a - 3.05f, 4.23f, .688f, .25f, .78f, tinta);
        painel(a - 3.05f, 4.23f, .688f, .78f, .25f, tinta);
        nome("PHARMACY", a + .47f, 4.23f, .69f, .70f, tinta);
        V ponto = p(a - w * .5f + .63f, 4.15f, 1.45f);
        m.box(ponto, {1.57f, .09f, .09f}, Mat(0x373931, METAL));
        ponto += n * .89f;
        m.box(ponto, {.44f, 1.38f, .19f}, Mat(0x33753b));
        m.box(ponto, {1.38f, .44f, .20f}, Mat(0x33753b));
        m.box(ponto, {.29f, 1.23f, .23f}, Mat(0x96dd4d, NEON));
        m.box(ponto, {1.23f, .29f, .24f}, Mat(0x96dd4d, NEON));
    }
    void toldo(float a, float w, int cor, bool listras) const {
        int div = listras ? int(w * 1.6f) * 2 + 1 : 1;
        for (int i = 0; i < div; ++i) {
            float x = a - w * .5f + i * w / div, dx = w / div;
            V b = p(x, 2.98f, 1.48f), t = p(x, 3.85f, .13f);
            int pano = i % 2 ? 0xe3d3af : cor;
            m.quad(t, t + u * dx, b + u * dx, b, pano);
            m.quad(b, b + u * dx, b + u * dx - cima * .22f, b - cima * .22f, pano);
            if (i == 0) m.tri(t, b, p(x, 2.98f, .13f), pano);
            if (i == div - 1) m.tri(t + u * dx, b + u * dx, p(x + dx, 2.98f, .13f), pano);
        }
    }
    void lojasTerreo(Sorte& s, Mat parede, int cor, bool hotel) const {
        const Mat caixilho(0x303538, METAL), bege(0xd4cbb6, WALL);
        painel(0, .39f, .016f, larg, .48f, 0x817e76);
        int count = hotel ? 1 : std::max(2, int(larg / 9));
        float modulo = larg / count;
        int t = toldos[s.indice(10)];
        for (int i = 0; i < count; ++i) {
            const float a = (i + .5f) * modulo - larg * .5f, w = modulo - .83f;
            int vidros = 2 * std::max(2, int(w / 3.1f));
            float delta = w / vidros;
            painel(a, 2.02f, .04f, w + .15f, 3.81f, caixilho);
            for (int j = 0; j < vidros; ++j) {
                float x = a + (j + .5f) * delta - w * .5f;
                painel(x, 2.03f, .062f, delta - .08f, 3.68f, janela(s, true));
                if (j == vidros / 2 || j == vidros / 2 - 1) {
                    float puxador = a + (j - vidros / 2 + .5f) * .38f;
                    painel(x, 1.39f, .09f, delta - .03f, .05f, 0xb8aea0);
                    painel(puxador, 1.32f, .099f, .04f, .53f, Mat(0xd9cbb7, METAL));
                    painel(x, .255f, .09f, delta - .1f, .14f, caixilho);
                } else {
                    painel(x, .36f, .085f, delta, .42f, bege);
                    if (s.num() < .22f) painel(x, 1.70f, .087f, .62f, .93f, Mat(detalhes[s.indice(10)], MATTE));
                }
            }
            painel(a, 2.62f, .085f, w, .12f, caixilho);
            if (hotel) {
                for (int j = 1; j < vidros; ++j)
                    if (j % 3 == 0 && std::abs(j - vidros / 2) > 1)
                        bloco(a + j * delta - w * .5f, 2.42f, .48f, 4.56f, .54f, parede);
                float entrada = std::min(w - .1f, 11.7f);
                bloco(a, 3.70f, entrada, .51f, 2.00f, caixilho);
                bloco(a, 4.01f, entrada + .23f, .17f, 2.11f, bege);
                painel(a, 3.57f, 2.02f, entrada - .05f, .04f, Mat(0xffe5b4, NEON));
                nome(hoteis[s.indice(15)], a, 3.79f, 2.025f, .31f, Mat(0xffedd4, NEON));
            } else {
                if (s.num() < .4f) t = toldos[s.indice(10)];
                bloco(a, 4.23f, w + .21f, .89f, .20f, t);
                if (s.num() < .63f)
                    toldo(a, w, t, s.num() < .34f);
                else
                    bloco(a, 3.68f, w + .14f, .21f, 1.02f, bege);
                const char* rotulo = lojas[s.indice(23)];
                if (i == 0 && w > 7.4f && o.x > 0 && ((o.z > 20 && o.z < 40) || (o.z > 455 && o.z < 475)))
                    farmacia(a, w);
                else
                    nome(rotulo, a, 4.24f, .246f, .51f, t == 0xd7c09b ? 0x222625 : 0xfff2de);
            }
        }
        for (int j = 0; j <= count; ++j) {
            float x = (j - .5f * count) * modulo;
            if (j == 0) x += .2f;
            if (j == count) x -= .2f;
            bloco(x, 2.45f, j == 0 || j == count ? .35f : .61f, 4.65f, .32f, parede);
        }
        bloco(0, 4.88f, larg, .27f, .66f, parede);
        painel(0, 4.84f, .69f, larg, .046f, cor);
    }
    void sacada(float y, float x, float w, Mat parede, int parapeito) const {
        bloco(x, y, w, .205f, 1.48f, parede);
        painel(x, y + .57f, 1.418f, w, .93f, Mat(parapeito, WINDOW));
        painel(x, y + 1.066f, 1.431f, w, .070f, Mat(0x969a95, METAL));
        int count = std::max(2, int(w / 1.82f));
        for (int i = 0; i <= count; ++i)
            painel(x - w * .5f + i * w / count, y + .58f, 1.442f, .052f, .95f, 0x5c6666);
        for (int sinal : {-1, 1}) {
            V a = p(x + sinal * .5f * w, y + .104f, 1.421f), b = a - n * 1.425f;
            m.quad(a, b, b + cima * .938f, a + cima * .938f, Mat(parapeito, WINDOW));
        }
    }
    void pavimentos(Sorte& s, int andares, int estilo, Mat parede, int detalhe, bool lateral) const {
        bool cortina = estilo == 2;
        bool deco = estilo == 0;
        int colunas = std::max(4, 2 * int(larg / (deco ? 7.f : 5.95f)));
        float passo = (larg - 1.f) / colunas;
        int div = colunas >= 10 ? 3 : 2;
        bool varanda = (estilo == 1 || estilo == 3) && (!lateral || s.num() < .27f);
        int vidro = s.num() < .4f ? 0x2b5255 : 0x39636b;
        if (lateral) {
            painel(0, 1.97f, .03f, larg - 1.22f, 3.55f, Mat(0x222c31, WINDOW));
            for (int i = 1; i < colunas; ++i)
                bloco(-larg * .5f + .5f + i * passo, 2.15f, .41f, 3.98f, .24f, parede);
            bloco(0, 4.75f, larg, .36f, .38f, parede);
        }
        const float altura = andares * 3.21f;
        Sorte persiana{s.s | 1u};
        if (cortina) painel(0, 5 + altura * .50f, .009f, larg - .48f, altura, Mat(0x56686c, METAL));
        for (int k = 0; k < andares; ++k) {
            float y = 5.f + 3.21f * k;
            for (int j = 0; j < colunas; ++j) {
                float x = (j + .5f - .5f * colunas) * passo;
                bool porta = varanda && (j < div || j >= colunas - div);
                float w = cortina ? passo - .08f : porta ? passo - .20f : passo * (deco ? .59f : .72f);
                float h = cortina ? 2.88f : porta ? 2.77f : 1.79f;
                float yc = y + (cortina ? 1.605f : porta ? 1.49f : 1.75f);
                if (!cortina) painel(x, yc, .023f, w + .12f, h + .13f, 0x4b4b47);
                painel(x, yc, .042f, w, h, janela(s, cortina || varanda));
                // Persianas em posições independentes e montantes com relevo.
                if (persiana.num() < .27f) {
                    float queda = h * persiana.entre(.15f, .71f);
                    painel(x, yc + .5f * (h - queda), .052f, w, queda,
                           Mat(persiana.num() < .5f ? 0x899496 : 0x787b77, WINDOW));
                    painel(x, yc + .5f * h - queda, .058f, w, .038f, 0x404849);
                }
                if (!cortina && !porta) {
                    for (int sinal : {-1, 1})
                        bloco(x + sinal * (.5f * w + .074f), yc, .078f, h + .19f, .13f, parede);
                    bloco(x, yc + .5f * h + .086f, w + .245f, .106f, .14f, parede);
                }
                if (!lateral || deco || k < 4) {
                    painel(x, yc, .066f, .078f, h, 0xb7b9b3);
                    if (!cortina) painel(x, yc + h * .22f, .067f, w, .061f, 0xb7b9b3);
                    if (!porta && !cortina) bloco(x, yc - h * .5f - .049f, w + .32f, .122f, .18f, parede);
                }
            }
            if (varanda) {
                for (int i : {-1, 1})
                    sacada(y + .046f, i * (.5f * larg - .5f * div * passo - .28f), div * passo + .47f, parede,
                           vidro);
            }
            if (cortina || deco || estilo == 3) {
                bloco(0, y + .027f, larg + .07f, deco ? .19f : .245f, deco ? .48f : .29f, parede);
                if (deco) painel(0, y + .032f, .505f, larg + .07f, .056f, detalhe);
            }
        }
        if (varanda || estilo == 4 || deco) {
            for (int r : {-1, 1}) {
                float x = (varanda ? larg * .5f - div * passo - .48f : larg * .5f - .31f) * r;
                bloco(x, 5.06f + .5f * altura, .36f, altura + .22f, .36f, parede);
            }
        }
        bloco(0, 5.03f + altura, larg + .06f, .32f, cortina ? .53f : .41f, parede);
        if (!lateral && deco) {
            // Pilastra canelada sobre a entrada, estilo Streamline Moderne.
            bloco(0, 6.10f + .5f * altura, 1.35f, altura + 2.06f, .66f, parede);
            for (int j = -1; j <= 1; ++j)
                bloco(.34f * j, 6.17f + .5f * altura, .147f, altura + 1.55f, .82f, detalhe, .63f);
            for (int j = 0; j < 3; ++j)
                bloco(0, altura + 6.51f - j * .24f, 2.0f + j * .72f, .135f, .92f, parede, .07f);
            if (andares >= 2) {
                bloco(1.14f, 5.81f + .5f * altura, 1.05f, altura - .07f, .88f, detalhe);
                for (int j = 0; j < 5; ++j) {
                    char letra[] = {"HOTEL"[j], 0};
                    nome(letra, 1.14f, 5.75f + .5f * altura + (2 - j) * 1.04f, .922f, .77f,
                         Mat(0xffe3b7, NEON));
                }
            }
        }
    }
};

// Caixa d'água, sala de máquinas, condensadoras e mastros nas coberturas.
inline void cobertura(Mesh& m, V o, float larg, float prof, Mat parede, bool alto) {
    float h = alto ? 3.55f : 1.60f;
    V centro = o + V(prof * .12f, 0, -larg * .13f);
    m.box(centro + cima * (h * .5f), V(prof * .42f, h, larg * .29f), parede);
    m.box(centro + cima * h, V(prof * .43f, .24f, larg * .30f), 0xa69f95);
    for (int i = 0; i < 3; ++i) {
        V pos = o + V(-prof * .22f, .49f, i * 2.f - larg * .24f);
        m.box(pos, V(2.35f, 1.f, 1.65f), Mat(0x9e9d91, METAL));
        m.box(pos + cima * .52f, V(1.79f, .065f, 1.13f), 0x494a49);
    }
    if (alto) {
        m.box(o + V(0, .38f, .475f * larg), V(prof, .75f, .19f), parede);
        for (int i = 0; i < 3; ++i) {
            V p = centro + V(-2.f + i * 1.72f, h, 1.f);
            m.box(p + cima * .65f, V(.47f, 1.34f, .47f), 0x77787b);
            m.box(p + cima * 2.38f, V(.092f, 3.8f, .092f), 0x666264);
        }
    }
}
inline void edificar(Mesh& m, Sorte& s, float lado, float z, float larg, int estilo, int andares) {
    bool alto = andares >= 7;
    float prof = s.entre(18.f, 27.f);
    float altura = 5.35f + 3.21f * andares;
    Mat parede(tintas[s.indice(10)], WALL);
    int detalhe = detalhes[s.indice(10)];
    float recuo = 16.04f + s.entre(.0f, .54f);
    V origem(lado * recuo, 0, z), eixo(lado, 0, 0);
    V centro = origem + eixo * (prof * .5f);
    m.box(centro + cima * (altura * .5f), V(prof, altura, larg), parede);
    Fachada frente(m, origem, -eixo, larg);
    frente.lojasTerreo(s, parede, detalhe, alto || (estilo == 0 && s.num() < .40f));
    frente.pavimentos(s, andares, estilo, parede, detalhe, false);
    for (int k : {-1, 1}) {
        V direcao(0, 0, k);
        Fachada lateral(m, centro + direcao * (larg * .5f), direcao, prof);
        lateral.pavimentos(s, andares, estilo, parede, detalhe, true);
    }
    cobertura(m, centro + cima * altura, larg, prof, parede, alto);
    if (estilo == 0) {
        // Frisos de canto em quarto de círculo nas três faces visíveis.
        for (float k : {-1.f, 1.f}) {
            V base = origem + V(0, 0, k * larg * .5f);
            for (int j = 0; j <= andares; ++j) {
                float h = 5.027f + 3.21f * j, raio = j < andares ? .48f : .41f;
                V a = base + cima * h;
                V dy = cima * (j < andares ? .095f : .16f);
                V ant = a - eixo * raio;
                for (int i = 1; i <= 10; ++i) {
                    float ang = PI * .05f * i;
                    V b = a - eixo * (raio * std::cos(ang)) + V(0, 0, k * raio * std::sin(ang));
                    m.quad(ant - dy, b - dy, b + dy, ant + dy, parede);
                    m.tri(a + dy, b + dy, ant + dy, parede);
                    m.tri(a - dy, b - dy, ant - dy, parede);
                    ant = b;
                }
            }
        }
    }
    if (alto && estilo == 1) {
        for (int k : {-1, 1}) {
            V base = origem + eixo * 2.4f + V(0, altura - .20f, k * larg * .335f);
            m.box(base + cima * 1.54f, V(4.75f, 3.12f, 3.44f), parede);
            m.box(base + cima * 3.11f, V(4.83f, .14f, 3.57f), 0xaaa699);
            for (float x : {-.68f, .68f})
                m.box(base + cima * 1.66f - eixo * 2.39f + V(0, 0, x), V(.07f, 1.84f, .92f),
                      Mat(0x4a5355, WINDOW));
        }
        frente.nome(hoteis[s.indice(15)], 0, altura + .71f, -.14f, .86f, Mat(0xf3ecdb));
        m.box(origem + eixo * 1.f + cima * (altura + .65f), V(1.5f, 1.49f, larg * .56f), Mat(detalhe, WALL));
    }
}
// Torres de segunda e terceira fileira, com menos detalhes à distância.
inline void fundo(Mesh& m, Sorte& s, float lado, float x, float z, float w, int pisos) {
    float d = s.entre(18.f, 30.f), h = pisos * 3.3f;
    V centro(lado * x, 0, z);
    Mat parede(tintas[s.indice(10)], WALL);
    m.box(centro + cima * (h * .5f), V(d, h, w), parede);
    m.box(centro + cima * (h + 1.6f), V(.37f * d, 3.2f, .44f * w), parede);
    bool alto = s.num() < .35f;
    Mat vidro = janela(s, true);
    for (V n : {V(-lado, 0, 0), V(0, 0, 1), V(0, 0, -1)}) {
        float t = n.x != 0 ? w : d;
        Fachada f(m, centro + n * ((n.x != 0 ? d : w) * .5f), n, t);
        for (int k = 0; k < pisos; ++k) {
            float y = 1.68f + 3.3f * k;
            f.painel(0, y, .042f, t - .7f, alto ? 2.61f : 2.03f, k % 3 ? vidro : janela(s, true));
            if (alto) f.painel(0, y - 1.37f, .095f, t - .38f, .26f, 0xa4a79d);
        }
        int partes = std::max(4, int(t / 3));
        for (int i = 1; i < partes; ++i)
            f.painel(t * (float(i) / partes - .5f), h * .5f, .14f, i % 3 ? .16f : .99f, h, parede);
    }
}
inline void quadra(Mesh& m, Sorte& s, float lado, float z, int i) {
    bool duas = s.num() < .77f;
    float largura = s.entre(29.f, 40.f);
    int estilo = 1 + s.indice(4);
    int pisos = 9 + s.indice(13);
    if ((i + int(lado) * 2) % 5 == 0) {
        estilo = 1;
        pisos = 21;
    }
    if (s.num() < .22f) {
        estilo = 0;
        pisos = 3 + s.indice(2);
    }
    float dir = s.num() < .5f ? 1.f : -1.f;
    if (!duas) largura = 27.f;
    edificar(m, s, lado, z + dir * (38.f - largura * .5f), largura, estilo, pisos);
    if (duas) {
        float w = 76.f - largura - s.entre(2.f, 4.f);
        int a = s.indice(4), e = a == 0 ? 4 : a == 1 ? 2 : 0;
        edificar(m, s, lado, z - dir * (38.f - w * .5f), w, e, e == 0 ? 1 + s.indice(4) : 3 + s.indice(5));
    } else {
        edificar(m, s, lado, z + dir * 1.5f, 22.f, 0, 1 + s.indice(3));
        int e = 2 + s.indice(3);
        edificar(m, s, lado, z - dir * 27.f, 22.f, e, 3 + s.indice(6));
    }
    fundo(m, s, lado, 62.f, z - 18.f, 31.f, 5 + s.indice(19));
    fundo(m, s, lado, 63.f, z + 18.f, 33.f, 3 + s.indice(14));
    float centro = z + s.entre(-14.f, 14.f);
    fundo(m, s, lado, 110.f, centro, 42.f, 12 + s.indice(21));
}
} // namespace orla

inline void cidade(Mesh& m) {
    orla::Sorte s{1664525};
    for (int i = -2; i <= 10; ++i)
        for (float lado : {-1.f, 1.f}) orla::quadra(m, s, lado, 50 + i * 100.f, i);
}
