#pragma once
#include "mesh.h"
#include <vector>
#include <algorithm>
#include <cmath>

namespace garagem {
constexpr float tau = 6.28318530718f;
inline float sat(float x) { return std::clamp(x, 0.f, 1.f); }
inline float sq(float x) { return x * x; }
inline float ease(float x) {
    x = sat(x);
    return x * x * (3 - 2 * x);
}
inline float interp(float x, std::initializer_list<std::pair<float, float>> keys) {
    auto k = keys.begin();
    if (x < k->first) return k->second;
    for (auto q = k + 1; q != keys.end(); k++, q++) {
        if (x < q->first) return k->second + (q->second - k->second) * (x - k->first) / (q->first - k->first);
    }
    return k->second;
}
struct Forma {
    bool suv;
    float meia, raio, eixo, base, teto;
    Forma(bool p)
        : suv(p), meia(p ? 2.60f : 2.34f), raio(p ? .426f : .345f), eixo(p ? 1.535f : 1.395f),
          base(p ? .27f : .15f), teto(p ? 1.874f : 1.26f) {}
    float largura(float z) const {
        if (suv) return 1.024f - .06f * ease((std::abs(z) - 2.25f) / .38f);
        return .966f + .059f * std::exp(-sq((z + 1.40f) / .70f)) + .04f * std::exp(-sq((z - 1.395f) / .54f)) -
               .103f * ease((z - 1.91f) / .58f) - .055f * ease((-z - 2.1f) / .31f);
    }
    float capot(float z) const {
        if (suv)
            return interp(z, {{-2.6f, 1.16f},
                              {-2.35f, 1.21f},
                              {-.30f, 1.18f},
                              {1.37f, 1.16f},
                              {2.36f, 1.095f},
                              {2.6f, 1.01f}});
        return interp(z, {{-2.34f, .81f},
                          {-2.20f, .815f},
                          {-1.35f, .84f},
                          {-.6f, .779f},
                          {.3f, .76f},
                          {1.07f, .723f},
                          {1.67f, .67f},
                          {2.21f, .563f},
                          {2.34f, .503f}});
    }
    float ala(float z) const {
        if (suv) return capot(z) - .045f;
        return interp(z, {{-2.34f, .77f},
                          {-1.95f, .832f},
                          {-1.46f, .885f},
                          {-1.29f, .88f},
                          {-.73f, .799f},
                          {-.25f, .761f},
                          {.68f, .776f},
                          {1.24f, .824f},
                          {1.46f, .82f},
                          {1.65f, .79f},
                          {2.01f, .68f},
                          {2.34f, .527f}});
    }
};

struct Oficina : Forma {
    Mesh& m;
    float t, percurso;
    int id;
    Mat vermelho{0xcb2708, PAINT}, preto{0x11151b, PAINT}, branco{0xf3f1eb, PAINT}, pneu{0x191a1c, RUBBER},
        piche{0x06080b, RUBBER}, plast{0x15191d, MATTE}, carbono{0x222629, METAL}, janela{0x101a28, GLASS},
        cromado{0xd5d6d0, CHROME}, liga{0x525c66, METAL}, farol{0xf0faff, LIGHT, 1.35f}, lanterna, azul, rubi,
        tinta;
    Oficina(Mesh& malha, bool p, float seg, int num, float metros)
        : Forma(p), m(malha), t(seg), percurso(metros), id(num) {
        tinta = suv ? preto : vermelho;
        float q = t - (p ? .18f : 0.f);
        bool freio = (q > 10.5f && q < 11.5f) || (q > 21 && q < 22);
        lanterna = Mat(0xff1c0a, LIGHT, freio ? 3.55f : .77f);
        int passo = int(16 * t + id * 3) % 8;
        rubi = passo == 0 || passo == 2 ? Mat(0xff1106, LIGHT, 6) : Mat(0xad0a05, NEON, .76f);
        azul = passo == 4 || passo == 6 ? Mat(0x083aff, LIGHT, 6) : Mat(0x1445aa, NEON, .8f);
    }
    void fita(V a, V b, float r, Mat mat) { m.cyl(a, b, r, r, mat, 5, false); }
    void linha(std::initializer_list<V> pontos, float r, Mat mat) {
        for (auto it = pontos.begin(); it + 1 < pontos.end(); ++it) fita(*it, *(it + 1), r, mat);
    }
    // Constrói painéis de carroceria com normais contínuas entre faixas.
    template <class F> void grade(int nx, int ny, F ponto, Mat mat) {
        int w = nx + 1;
        std::vector<V> v(w * (ny + 1)), n(v.size());
        for (int j = 0; j <= ny; j++)
            for (int i = 0; i <= nx; i++) v[j * w + i] = ponto(float(i) / nx, float(j) / ny);
        for (int j = 0; j <= ny; j++)
            for (int i = 0; i <= nx; i++) {
                int k = j * w + i;
                V d = cross(v[k + (i < nx)] - v[k - (i > 0)], v[k + (j < ny) * w] - v[k - (j > 0) * w]);
                n[k] = dot(d, d) > 1.e-16f ? norm(d) : V{0, 1, 0};
            }
        for (int j = 0; j < ny; j++)
            for (int i = 0; i < nx; i++) {
                int a = j * w + i, b = a + 1, c = b + w, d = a + w;
                m.smooth(v[a], v[b], v[c], n[a], n[b], n[c], mat);
                m.smooth(v[c], v[d], v[a], n[c], n[d], n[a], mat);
            }
    }
    // Roda de liga com borda diamantada, sulcos, disco recuado e pinça fixa.
    void roda(float s, float z) {
        float R = raio, borda = suv ? .992f : largura(z) - .015f;
        float r = R * (suv ? .645f : .755f);
        auto p = [&](float x, float raioLocal, float a) {
            return V{s * (borda + x), R + raioLocal * std::sin(a), z + raioLocal * std::cos(a)};
        };
        auto anel = [&](float x1, float r1, float x2, float r2, Mat cor) {
            grade(
                32, 1, [&](float u, float v) { return p(x1 + (x2 - x1) * v, r1 + (r2 - r1) * v, u * tau); },
                cor);
        };
        anel(-.294f, r, -.285f, .93f * R, pneu);
        anel(-.285f, .93f * R, -.254f, R, pneu);
        anel(-.254f, R, -.057f, R, pneu);
        anel(-.057f, R, -.018f, .966f * R, pneu);
        anel(-.018f, .966f * R, -.002f, .90f * R, pneu);
        anel(-.002f, .90f * R, 0, .865f * R, Mat(0x222326, RUBBER));
        anel(0, .865f * R, -.011f, r, pneu);
        anel(-.011f, r, -.008f, r - .015f, suv ? liga : cromado);
        anel(-.008f, r - .015f, -.024f, r - .026f, carbono);
        anel(-.024f, r - .026f, -.19f, r - .026f, piche);
        auto eixoX = [&](float a, float b, float rr, Mat cor, int seg = 24) {
            m.cyl(p(a, 0, 0), p(b, 0, 0), rr, rr, cor, seg);
        };
        eixoX(-.3f, -.103f, r, piche);
        eixoX(-.102f, -.087f, r * .81f, liga);
        anel(-.086f, .79f * r, -.086f, .73f * r, carbono);
        eixoX(-.089f, -.018f, .077f, carbono, 12);
        eixoX(-.020f, -.009f, .033f, cromado, 10);
        m.box(p(-.068f, -.70f * r, 0), {.026f, .19f, .067f}, suv ? carbono : Mat(0xffb308, PAINT));
        int count = suv ? 7 : 5;
        // O ponto de contato se move para trás em relação ao centro da roda.
        float giro = -percurso / R;
        for (int i = 0; i < count; i++) {
            float a = giro + tau * i / count;
            for (int lado : {-1, 1}) {
                V A = p(-.018f, .059f, a - .28f * lado), B = p(-.018f, .070f, a + .09f * lado);
                V C = p(-.022f, r - .017f, a + .264f * lado), D = p(-.018f, r - .014f, a + .097f * lado);
                V e{-s * .037f, 0, 0};
                m.quad(A, B, C, D, suv ? carbono : liga);
                m.quad(A, D, D + e, A + e, carbono);
                m.quad(B, C, C + e, B + e, plast);
                if (!suv) fita(A, D, .005f, cromado);
            }
            V P = p(-.011f, .048f, a);
            m.cyl(P, P + V{.012f * s, 0, 0}, .008f, .008f, cromado, 5);
        }
        // Forro escuro da caixa de roda, atrás do pneu.
        m.cyl(p(-.39f, 0, 0), p(-.31f, 0, 0), R * .991f, R * .991f, piche, 24);
    }
    float altura(float z, float u) const {
        float crista = ala(z);
        float h = capot(z);
        float e = ease((u - .54f) / .36f);
        return h * (1 - e) + crista * e + .012f * (1 - u * u) - .033f * sq(sat((u - .91f) / .09f));
    }
    V tampo(float s, float z, float u, float dy = 0) const {
        return {s * largura(z) * u, altura(z, u) + dy, z};
    }
    float guarda(float z) const {
        float d = std::abs(std::abs(z) - eixo), R = raio + (suv ? .062f : .044f);
        if (d < R) return raio + std::sqrt(std::max(0.f, R * R - d * d));
        return raio + (base - raio) * sat((d - R) / .035f);
    }
    float recuo(float v) const {
        return interp(v, {{0, .075f}, {.09f, .035f}, {.25f, .026f}, {.61f, .016f}, {.82f, 0}, {1, 0}});
    }
    V lateral(float s, float z, float v, float dx = 0) const {
        float f = guarda(z);
        return {s * (largura(z) - recuo(v) + dx), f + (altura(z, 1) - f) * v, z};
    }
    void carroceria(float s) {
        std::vector<float> zs;
        float R = raio + (suv ? .062f : .044f);
        for (float pos : {-eixo, eixo}) {
            zs.push_back(pos - R - .035f);
            for (int i = 0; i <= 18; i++) zs.push_back(pos - R * std::cos(PI * i / 18));
            zs.push_back(pos + R + .035f);
        }
        for (int i = 0; i <= 54; i++) {
            float z = meia * (i / 27.f - 1.f);
            if (std::abs(std::abs(z) - eixo) > R + .044f) zs.push_back(z);
        }
        std::sort(zs.begin(), zs.end());
        int N = int(zs.size()) - 1;
        auto Z = [&](float u) { return zs[int(u * N + .5f)]; };
        grade(12, N, [&](float u, float v) { return tampo(s, Z(v), u); }, tinta);
        grade(10, N, [&](float u, float v) { return lateral(s, Z(v), u); }, tinta);
        // Umbral e canal de sombra na transição inferior.
        for (int i = 0; i < N; i++) {
            auto pt = [&](int j) { return lateral(s, zs[j], 0); };
            V a = pt(i), b = pt(i + 1), in{-s * .37f, 0, 0};
            m.quad(a, b, b + in, a + in, piche);
            if (std::abs(std::abs((a.z + b.z) / 2) - eixo) < R + .036f) {
                auto loc = [&](V p, float dy, float dx) {
                    float sign = p.z > 0 ? 1 : -1;
                    V dir = norm(V{0, std::max(0.f, p.y - raio), p.z - sign * eixo});
                    return V{s * (largura(p.z) + dx), p.y, p.z} + dir * dy;
                };
                Mat mat = suv ? plast : tinta;
                m.quad(a, b, loc(b, 0, 0), loc(a, 0, 0), mat);
                m.quad(loc(a, 0, 0), loc(b, 0, 0), loc(b, .012f, .012f), loc(a, .012f, .012f), mat);
                m.quad(loc(a, .012f, .012f), loc(b, .012f, .012f), loc(b, .042f, .005f), loc(a, .042f, .005f),
                       mat);
                m.quad(loc(a, .042f, .005f), loc(b, .042f, .005f), loc(b, .06f, -.025f), loc(a, .06f, -.025f),
                       mat);
            }
        }
        // Cortes transversais da dianteira e da traseira.
        for (float d : {-1.f, 1.f}) {
            float z = d * meia;
            grade(
                12, 10,
                [&](float u, float v) {
                    V p = lateral(s, z, v);
                    return V{p.x * u, base + (altura(z, u) - base) * v, z + d * .068f * (1 - u * u)};
                },
                tinta);
            // Encontro do capô com o para-choque.
            grade(
                12, 1, [&](float u, float v) { return tampo(s, z, u) + V{0, 0, d * .068f * (1 - u * u) * v}; },
                tinta);
        }
        m.box({s * .952f, base + .003f, 0}, {.173f, .076f, 2 * (eixo - R - .036f)}, carbono);
        m.box({s * .942f, base + .043f, 0}, {.15f, .039f, 2 * (eixo - R - .042f)}, tinta);
        roda(s, eixo);
        roda(s, -eixo);
    }
    void cabine(float s) {
        // v=0 na linha de cintura, v=1 na calha do teto.
        auto coluna = [&](float d, float u, float v) {
            float z0 = d > 0 ? (suv ? 1.238f : 1.063f) : (suv ? -2.468f : -1.798f);
            z0 += d * ((suv && d < 0 ? .034f : .144f) * (1 - u * u));
            float z1 = d > 0 ? (suv ? .565f : .105f) : (suv ? -2.292f : -.873f);
            z1 += d * (.081f * (1 - u * u));
            float w0 = suv ? .907f : .85f, w1 = suv ? .787f : .651f;
            float y0 = altura(z0, u * w0 / largura(z0)) - .021f;
            return V{s * u * (w0 + (w1 - w0) * v + .037f * 4 * v * (1 - v)),
                     y0 + (teto - .041f * u * u - y0) * v + .053f * 4 * v * (1 - v),
                     z0 + (z1 - z0) * v + .055f * d * 4 * v * (1 - v)};
        };
        auto tetoP = [&](float u, float v) {
            return mix(coluna(-1, u, 1), coluna(1, u, 1), v) + V{0, .03f * 4 * v * (1 - v), 0};
        };
        grade(8, 8, tetoP, tinta);
        for (float d : {-1.f, 1.f}) {
            // Vidros envolventes e pilares integrados à carroceria.
            float borda = suv ? .932f : .91f;
            grade(12, 7, [&](float u, float v) { return coluna(d, u * borda, v); }, janela);
            grade(2, 7, [&](float u, float v) { return coluna(d, borda + u * (1 - borda), v); }, tinta);
            for (int i = 0; i < 8; i++) {
                fita(coluna(d, i / 8.f, 1), coluna(d, (i + 1) / 8.f, 1), .015f, tinta);
                fita(coluna(d, i / 8.f, .066f), coluna(d, (i + 1) / 8.f, .066f), .015f, piche);
            }
            for (int i = 0; i < 7; i++) {
                fita(coluna(d, borda, i / 7.f), coluna(d, borda, (i + 1) / 7.f), .009f, plast);
            }
        }
        auto lateralP = [&](float u, float v) {
            V p = mix(coluna(-1, 1, v), coluna(1, 1, v), u);
            p.x += s * .037f * 4 * u * (1 - u);
            p.y += .018f * 4 * u * (1 - u) * v;
            if (!suv) p.y += .044f * 4 * u * (1 - u) * (1 - v);
            return p;
        };
        grade(15, 7, lateralP, janela);
        auto margem = [&](float a, float b, float c, float d, Mat mat) {
            grade(
                3, 7,
                [&](float u, float v) {
                    float ini = a + (c - a) * v, fim = b + (d - b) * v;
                    return lateralP(ini + (fim - ini) * u, v) + V{s * .012f, 0, 0};
                },
                mat);
        };
        margem(0, suv ? .08f : .388f, 0, suv ? .06f : .165f, tinta);
        margem(.972f, 1, .949f, 1, tinta);
        if (suv) {
            margem(.63f, .677f, .701f, .758f, plast);
            margem(.308f, .35f, .359f, .398f, plast);
        } else
            margem(.468f, .485f, .279f, .302f, plast);
        for (int i = 0; i < 15; i++) {
            float u = i / 15.f, v = (i + 1) / 15.f;
            fita(lateralP(u, .046f), lateralP(v, .046f), .014f, suv ? liga : preto);
            fita(lateralP(u, .985f), lateralP(v, .985f), .018f, tinta);
            auto cintura = [&](float a) {
                V p = lateralP(a, .052f);
                return V{s * (largura(p.z) - .031f), altura(p.z, .97f) - .014f, p.z};
            };
            m.quad(cintura(u), cintura(v), lateralP(v, .04f), lateralP(u, .04f), tinta);
        }
        // Espelhos retrovisores aerodinâmicos.
        float z = suv ? .985f : .616f, y = suv ? 1.246f : .862f;
        fita({s * .864f, y - .103f, z + .058f}, {s * 1.13f, y, z}, .037f, preto);
        float h = suv ? .097f : .067f;
        m.ball({s * 1.103f, y, z}, {.141f, h, .096f}, tinta, 12, 6);
        m.ball({s * 1.103f, y, z - .052f}, {.131f, h * .84f, .05f}, plast, 10, 6);
        m.ball({s * 1.103f, y, z - .065f}, {.123f, h * .76f, .045f}, cromado, 10, 6);
        fita({s * 1.13f, y, z + .094f}, {s * 1.225f, y, z + .063f}, .008f, Mat(0xffc364, NEON));
    }
    void flanco(float s) {
        auto face = [&](float z, float y, float d = 0.f) { return V{s * (largura(z) + d), y, z}; };
        if (suv) {
            m.box({s * 1.003f, .726f, 0}, {.046f, .806f, 2.006f}, branco);
            m.box({s * 1.028f, .507f, 0}, {.008f, .064f, 1.99f}, Mat(0x11233c, PAINT));
            m.box({s * 1.029f, .549f, 0}, {.008f, .011f, 1.99f}, Mat(0xc9a64d, METAL));
            m.box({s * 1.028f, .335f, 0}, {.018f, .069f, 2.03f}, carbono);
            for (float z : {-.978f, .063f, .982f}) {
                fita({s * 1.029f, .38f, z}, {s * 1.029f, 1.126f, z}, .0048f, piche);
                if (z < .5f) m.box({s * 1.047f, 1.034f, z + .132f}, {.038f, .048f, .184f}, preto);
            }
            V ez{0, 0, s}, ey{0, 1, 0};
            m.text("POLICE", {s * 1.038f, .81f, 0}, ez, ey, .306f, Mat(0x101b2e));
            m.text("BAY CITY", {s * 1.037f, .612f, 0}, ez, ey, .084f, Mat(0x101b2e));
            m.text("911", {s * 1.031f, 1.015f, -1.83f}, ez, ey, .134f, branco);
            m.box({s * 1.013f, .258f, 0}, {.155f, .06f, 2.04f}, plast);
            m.box({s * 1.09f, .265f, 0}, {.012f, .024f, 1.97f}, liga);
        } else {
            // Volume de aço estampado dos dois dutos à frente do eixo traseiro.
            V A = face(-.921f, .68f), B = face(.196f, .24f), C = face(-.693f, .268f, .004f),
              D = face(-.914f, .502f, .01f);
            m.quad(A, B, C, D, piche);
            m.quad(A + V{0, .046f, 0}, B + V{0, .026f, 0}, B, A, vermelho);
            m.quad(C, B, B + V{0, -.035f, 0}, C + V{0, -.074f, 0}, vermelho);
            for (int j = 0; j < 3; j++) {
                float u = .18f + .16f * j;
                fita(mix(A, B, u), mix(D, C, u), .009f, carbono);
            }
            linha({face(.89f, .744f, .001f), face(.911f, .529f, -.012f), face(.818f, .254f, -.023f),
                   face(.19f, .227f, -.017f)},
                  .005f, piche);
            linha({face(-.412f, .761f), face(-.468f, .63f), face(-.38f, .512f)}, .005f, piche);
            m.box(face(-.302f, .679f), {.021f, .027f, .143f}, carbono);
            // Vinco e filete do capô.
            for (int i = 0; i < 9; i++) {
                auto cap = [&](int j) { return tampo(s, 1.12f + .122f * j, .62f - .18f * j / 9, .003f); };
                fita(cap(i), cap(i + 1), .0046f, plast);
            }
        }
    }
    void placa(float z, float y) {
        float d = z < 0 ? -1 : 1;
        m.box({0, y, z}, {.414f, .174f, .029f}, piche);
        m.box({0, y, z + d * .018f}, {.386f, .15f, .01f}, Mat(0xf6edcf));
        m.text(suv ? (id % 2 ? "BC 741" : "BC 315") : "AR 680", {0, y, z + d * .026f}, {-d, 0, 0}, {0, 1, 0},
               .067f, Mat(0x132439));
        m.box({0, y + .054f, z + d * .026f}, {.37f, .017f, .002f}, Mat(0x1b546d));
    }
    void esportivo(float s) {
        auto frente = [&](float x, float y, float dist = .01f) {
            return V{s * x, y, meia + .068f * (1 - sq(x / .94f)) + dist};
        };
        auto tras = [&](float x, float y, float dist = .01f) {
            return V{s * x, y, -meia - .068f * (1 - sq(x / .96f)) - dist};
        };
        // Admissão bipartida e grandes entradas de refrigeração dos freios.
        m.quad(frente(0, .184f), frente(.582f, .184f), frente(.353f, .387f), frente(0, .36f), piche);
        m.quad(frente(.661f, .217f), frente(.855f, .216f), frente(.839f, .461f), frente(.451f, .426f), piche);
        for (int i = 0; i < 4; i++) {
            float y = .228f + i * .04f;
            fita(frente(0, y, .018f), frente(.526f - .056f * i, y, .018f), .006f, carbono);
            fita(frente(.66f - .04f * i, y + .014f, .017f), frente(.837f, y + .014f, .017f), .007f, carbono);
        }
        linha({frente(0, .171f, .027f),
               frente(.59f, .158f, .026f),
               frente(.63f, .185f, .019f),
               frente(.89f, .179f, .026f),
               {s * .99f, .15f, 2.02f}},
              .027f, carbono);
        linha({frente(.586f, .194f, .02f), frente(.409f, .414f, .02f), frente(.853f, .461f, .015f)}, .017f,
              vermelho);
        // Conjunto ótico inclinado, com duas assinaturas brancas e projetores.
        auto lente = [&](float u, float v, float h = 0.f) {
            float z = 2.334f - v * (.13f + .33f * u);
            V p = tampo(s, z, .512f + .41f * u + .153f * v * (1 - u), .009f + h);
            if (v < .25f) p.z += .047f * (1 - u) * (1 - v * 4);
            return p;
        };
        grade(9, 10, [&](float u, float v) { return lente(u, v); }, janela);
        for (int i = 0; i < 7; i++) {
            float a = i / 7.f, b = (i + 1) / 7.f;
            fita(lente(a, .11f, .011f), lente(b, .11f, .011f), .012f, farol);
            fita(lente(.91f, a, .009f), lente(.91f, b, .009f), .009f, farol);
        }
        for (float a : {.32f, .633f}) {
            V p = lente(a, .435f, .008f);
            m.ball(p, {.043f, .018f, .044f}, cromado, 8, 4);
            m.ball(p + V{0, .007f, .01f}, {.035f, .016f, .034f}, farol, 8, 4);
        }
        fita(lente(.979f, .46f, .013f), lente(.979f, .81f, .013f), .009f, Mat(0xff7b08, NEON));
        fita(frente(.454f, .46f, .014f), frente(.833f, .492f, .012f), .009f, farol);
        // Painel traseiro contínuo de vidro fumê e finas lâminas de LED.
        grade(
            10, 1, [&](float u, float v) { return tras(u * .931f, .57f + .046f * u + .132f * v, .007f); },
            janela);
        for (int i = 0; i < 8; i++) {
            float a = i / 8.f, b = (i + 1) / 8.f;
            fita(tras(.896f * a, .693f + .029f * a, .023f), tras(.896f * b, .693f + .029f * b, .023f), .014f,
                 lanterna);
        }
        linha({tras(.507f, .638f, .021f), tras(.856f, .659f, .021f), tras(.899f, .717f, .021f)}, .015f,
              lanterna);
        for (int i = 0; i < 3; i++)
            fita(tras(.57f + .112f * i, .678f, .018f), tras(.644f + .112f * i, .681f, .018f), .009f,
                 Mat(0x8b1009, NEON));
        m.quad(tras(.273f, .493f), tras(.858f, .552f), tras(.757f, .366f), tras(.295f, .354f), piche);
        for (int i = 0; i < 4; i++)
            fita(tras(.309f, .389f + .025f * i, .022f), tras(.746f + .019f * i, .412f + .032f * i, .022f),
                 .006f, carbono);
        m.quad(tras(0, .127f), tras(.83f, .13f), tras(.76f, .336f), tras(0, .344f), carbono);
        for (int i = 0; i < 3; i++) m.box(tras(.121f + i * .126f, .199f, .026f), {.019f, .18f, .091f}, plast);
        for (float x : {.558f, .704f}) {
            V o = tras(x, .246f, .077f);
            m.cyl(o - V{0, 0, .006f}, o + V{0, 0, .152f}, .074f, .072f, cromado, 16, false);
            m.cyl(o - V{0, 0, .004f}, o + V{0, 0, .087f}, .063f, .061f, piche, 16);
            m.cyl(o, o + V{0, 0, .001f}, .073f, .073f, liga, 16);
        }
        // Aileron de fibra de carbono com montantes recuados.
        m.quad({s * .477f, .774f, -2.10f}, {s * .477f, .948f, -2.24f}, {s * .477f, .954f, -2.31f},
               {s * .477f, .777f, -2.24f}, carbono);
        m.box({s * .459f, .956f, -2.26f}, {.918f, .029f, .22f}, carbono);
        m.box({s * .915f, .962f, -2.26f}, {.019f, .102f, .253f}, preto);
        fita({0, .976f, -2.373f}, {s * .91f, .976f, -2.373f}, .009f, tinta);
        fita({s * .91f, .174f, -2.353f}, {s * .989f, .168f, -1.922f}, .023f, carbono);
    }
    void viatura(float s) {
        Mat flash = s > 0 ? azul : rubi;
        // Frente alta, lentes duplas com frisos cromados e barra tubular.
        m.box({.341f * s, .82f, 2.662f}, {.69f, .342f, .061f}, piche);
        m.box({.682f * s, .919f, 2.633f}, {.584f, .163f, .068f}, liga);
        m.box({.672f * s, .924f, 2.675f}, {.531f, .131f, .018f}, janela);
        for (float x : {.592f, .736f}) {
            m.cyl({x * s, .924f, 2.68f}, {x * s, .924f, 2.69f}, .056f, .056f, cromado, 10);
            m.cyl({x * s, .924f, 2.69f}, {x * s, .924f, 2.70f}, .047f, .047f, farol, 10);
        }
        m.box({.894f * s, .933f, 2.696f}, {.089f, .068f, .018f}, Mat(0xff9b1f, NEON));
        linha({{.485f * s, .99f, 2.691f},
               {.94f * s, .99f, 2.691f},
               {.94f * s, .837f, 2.691f},
               {.821f * s, .837f, 2.691f}},
              .011f, farol);
        m.box({.715f * s, .745f, 2.64f}, {.448f, .088f, .06f}, piche);
        m.box({.697f * s, .745f, 2.672f}, {.37f, .035f, .01f}, farol);
        m.box({.284f * s, .866f, 2.69f}, {.57f, .316f, .044f}, piche);
        for (int i = 0; i < 5; i++)
            m.box({.273f * s, .728f + i * .063f, 2.716f}, {.545f, .024f, .019f}, i == 4 ? cromado : liga);
        m.box({.152f * s, .884f, 2.73f}, {.184f, .05f, .011f}, flash);
        m.box({.454f * s, .438f, 2.628f}, {.909f, .239f, .112f}, plast);
        m.box({.803f * s, .465f, 2.688f}, {.209f, .124f, .031f}, liga);
        m.box({.803f * s, .465f, 2.705f}, {.17f, .094f, .013f}, piche);
        m.box({.803f * s, .465f, 2.719f}, {.123f, .035f, .017f}, farol);
        for (int i = 0; i < 3; i++) m.box({.254f * s, .402f + i * .06f, 2.692f}, {.51f, .029f, .019f}, piche);
        linha({{s * .344f, .348f, 2.661f},
               {s * .344f, .419f, 2.865f},
               {s * .344f, 1.044f, 2.846f},
               {s * .344f, 1.072f, 2.657f}},
              .048f, carbono);
        for (float h : {.465f, .80f, .992f}) {
            fita({0, h, 2.827f}, {s * .383f, h, 2.827f}, .035f, plast);
        }
        // Travessa superior, unidades de LED e seus suportes.
        m.box({s * .575f, 1.911f, -.034f}, {.077f, .098f, .179f}, plast);
        m.box({s * .376f, 1.962f, -.036f}, {.751f, .042f, .253f}, plast);
        m.box({s * .363f, 2.064f, -.032f}, {.725f, .021f, .232f}, liga);
        for (int i = 0; i < 5; i++)
            m.box({s * (.081f + i * .143f), 2.019f, -.034f}, {.13f, .075f, .22f}, flash);
        fita({s * .7f, 1.87f, -2.19f}, {s * .7f, 1.908f, .408f}, .024f, carbono);
        for (float z : {-2.11f, -.412f, .333f}) m.box({s * .7f, 1.867f, z}, {.061f, .08f, .097f}, plast);
        m.box({s * .345f, 1.06f, 2.518f}, {.621f, .013f, .027f}, liga);
        // Tampa traseira, refletores, calha e terceira lanterna.
        m.box({s * .844f, .929f, -2.624f}, {.183f, .428f, .08f}, Mat(0x670700, GLASS));
        m.box({s * .844f, .936f, -2.671f}, {.135f, .307f, .022f}, piche);
        linha({{s * .80f, .776f, -2.69f},
               {s * .913f, .776f, -2.69f},
               {s * .913f, 1.102f, -2.69f},
               {s * .80f, 1.102f, -2.69f}},
              .021f, lanterna);
        m.box({s * .841f, .945f, -2.69f}, {.096f, .051f, .024f}, flash);
        m.box({s * .457f, .41f, -2.653f}, {.939f, .244f, .143f}, plast);
        m.box({s * .795f, .478f, -2.729f}, {.172f, .037f, .013f}, Mat(0x990a09, NEON));
        m.box({s * .403f, 1.847f, -2.349f}, {.81f, .059f, .233f}, tinta);
        m.box({s * .141f, 1.847f, -2.471f}, {.282f, .036f, .017f}, lanterna);
        m.box({s * .487f, 1.735f, -2.434f}, {.27f, .059f, .055f}, flash);
    }
    void montar() {
        m.box({0, base + .039f, 0}, {1.368f, .117f, 2 * meia - .036f}, piche);
        for (float s : {-1.f, 1.f}) {
            carroceria(s);
            cabine(s);
            flanco(s);
            if (suv)
                viatura(s);
            else
                esportivo(s);
        }
        if (suv) {
            fita({.592f, 1.891f, -1.855f}, {.63f, 2.37f, -1.919f}, .009f, piche);
            m.box({0, .925f, -2.664f}, {1.41f, .363f, .041f}, branco);
            m.text("POLICE", {0, .965f, -2.691f}, {1, 0, 0}, {0, 1, 0}, .192f, preto);
            m.text("BAY CITY", {0, .799f, -2.691f}, {1, 0, 0}, {0, 1, 0}, .076f, preto);
            m.text(id % 2 ? "741" : "315", {0, 1.931f, -1.167f}, {-1, 0, 0}, {0, 0, -1}, .503f, branco);
            placa(-2.697f, .643f);
        } else {
            m.text("V E L A", {0, .615f, -2.432f}, {1, 0, 0}, {0, 1, 0}, .059f, cromado);
            placa(-2.423f, .452f);
            m.tri({-.044f, .547f, 2.291f}, {.044f, .547f, 2.291f}, {0, .531f, 2.355f}, cromado);
        }
    }
};
} // namespace garagem
inline void carro(Mesh& m, bool policia, float t, int variante, float percurso) {
    garagem::Oficina(m, policia, t, variante, percurso).montar();
}
inline void carro(Mesh& m, bool policia, float t, int variante = 0) {
    carro(m, policia, t, variante, 26.f * t);
}
