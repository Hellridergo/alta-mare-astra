#pragma once
#include <embree4/rtcore.h>
#include "diretor.h"
#include "carros.h"
#include "rua.h"
#include "heli.h"
#include "cidade.h"
#include "arvores.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>

struct Cena {
    RTCDevice dev;
    RTCScene mundo, fixo;
    Mesh estatico, dinamico;
    V centros[4];
    unsigned cortes[4];
    // O cenário estático mantém sua árvore de interseção durante o filme.
    RTCScene bvh(Mesh& malha, bool vivo) {
        RTCScene s = rtcNewScene(dev);
        RTCGeometry g = rtcNewGeometry(dev, RTC_GEOMETRY_TYPE_TRIANGLE);
        if (vivo) rtcSetSceneBuildQuality(s, RTC_BUILD_QUALITY_LOW);
        size_t n = malha.f.size();
        struct I {
            unsigned a, b, c;
        };
        auto* pts = (V*)rtcSetNewGeometryBuffer(g, RTC_BUFFER_TYPE_VERTEX, 0, RTC_FORMAT_FLOAT3, 12, 3 * n);
        auto* idx = (I*)rtcSetNewGeometryBuffer(g, RTC_BUFFER_TYPE_INDEX, 0, RTC_FORMAT_UINT3, 12, n);
        for (unsigned i = 0; i < n; i++) {
            auto& f = malha.f[i];
            pts[i * 3] = f.a;
            pts[i * 3 + 1] = f.b;
            pts[i * 3 + 2] = f.c;
            idx[i] = {3 * i, 3 * i + 1, 3 * i + 2};
        }
        rtcCommitGeometry(g);
        rtcAttachGeometry(s, g);
        rtcReleaseGeometry(g);
        rtcCommitScene(s);
        return s;
    }
    Cena() {
        dev = rtcNewDevice("threads=4");
        mundo = nullptr;
        estatico.f.reserve(1400000);
        dinamico.f.reserve(125000);
        rua(estatico);
        cidade(estatico);
        arvores(estatico);
        obras(estatico);
        fixo = bvh(estatico, false);
        fprintf(stderr, "Cenário: %zu triângulos.\n", estatico.f.size());
    }
    ~Cena() {
        if (mundo) rtcReleaseScene(mundo);
        rtcReleaseScene(fixo);
        rtcReleaseDevice(dev);
    }
    void atualiza(float t) {
        if (mundo) rtcReleaseScene(mundo);
        dinamico.f.clear();
        for (int i = 0; i < 4; i++) {
            int base = dinamico.f.size();
            if (i == 3)
                heli(dinamico, t);
            else
                carro(dinamico, i > 0, t, i, pos(t, i).z);
            V p = pos(t, i), av = pos(t + .045f, i) - pos(t - .045f, i);
            float yaw = atan2f(av.x, av.z);
            float roll = i == 3 ? .125f * sinf(t * 1.52f) : -.011f * sinf(t * 3.1f + i);
            float pitch = i == 3 ? .11f + .046f * cosf(t * 1.3f) : .002f * sinf(10 * t + i);
            if (i != 3) p.y += .0045f * sinf(16 * t + i * 23.f);
            centros[i] = p;
            V w = norm(V(sinf(yaw), -pitch, cosf(yaw)));
            V r = norm(cross(V(0, 1, 0), w)), u = r * cosf(roll) + cross(w, r) * sinf(roll), v = cross(w, u);
            auto roda = [&](V a) { return u * a.x + v * a.y + w * a.z; };
            cortes[i] = dinamico.f.size();
            for (unsigned j = base; j < cortes[i]; j++) {
                auto& f = dinamico.f[j];
                f.a = p + roda(f.a);
                f.b = p + roda(f.b);
                f.c = p + roda(f.c);
                f.na = roda(f.na);
                f.nb = roda(f.nb);
                f.nc = roda(f.nc);
            }
        }
        RTCScene mov = bvh(dinamico, true);
        mundo = rtcNewScene(dev);
        for (auto s : {fixo, mov}) {
            RTCGeometry g = rtcNewGeometry(dev, RTC_GEOMETRY_TYPE_INSTANCE);
            rtcSetGeometryInstancedScene(g, s);
            rtcCommitGeometry(g);
            rtcAttachGeometry(mundo, g);
            rtcReleaseGeometry(g);
        }
        rtcCommitScene(mundo);
        rtcReleaseScene(mov);
    }
    const Face& face(unsigned i, unsigned j) const { return i ? dinamico.f[j] : estatico.f[j]; }
};

struct Texturas {
    std::vector<V> nuvens;
    std::vector<unsigned char> piso;
    int w, h;
    V sol = norm(V(-.38f, .97f, -.66f));
    float fase;
    Texturas() {
        piso.resize(2048 * 2048);
        FILE* fp = fopen("assets/asfalto.bin", "rb");
        if (!fp || fread(piso.data(), 1, piso.size(), fp) != piso.size()) {
            fprintf(stderr, "Falta assets/asfalto.bin\n");
            exit(2);
        }
        fclose(fp);
        fp = fopen("build/ceu.hdr", "rb");
        if (!fp) {
            fprintf(stderr, "Falta build/ceu.hdr\n");
            exit(2);
        }
        char linha[256];
        while (fgets(linha, sizeof(linha), fp) && strncmp(linha, "-Y ", 3));
        if (sscanf(linha, "-Y %d +X %d", &h, &w) != 2) exit(2);
        std::vector<unsigned char> l(w * 4);
        nuvens.resize(w * h / 2);
        int brilho = 0, sx = 0;
        for (int y = 0; y < h / 2; y++) {
            if (fgetc(fp) != 2 || fgetc(fp) != 2) exit(2);
            fgetc(fp);
            fgetc(fp);
            for (int k = 0; k < 4 * w;) {
                int n = fgetc(fp);
                if (n <= 0 || k + (n > 128 ? n - 128 : n) > 4 * w) exit(2);
                if (n > 128) {
                    memset(l.data() + k, fgetc(fp), n - 128);
                    k += n - 128;
                } else {
                    if (fread(l.data() + k, 1, n, fp) != (size_t)n) exit(2);
                    k += n;
                }
            }
            for (int x = 0; x < w; x++) {
                V c = V(l[x], l[x + w], l[x + 2 * w]) * ldexpf(1.f, int(l[x + 3 * w]) - 136);
                if (c.x > brilho) {
                    brilho = c.x;
                    sx = x;
                }
                nuvens[y * w + x] = {std::min(c.x, 12.f), std::min(c.y, 12.f), std::min(c.z, 12.f)};
            }
        }
        fclose(fp);
        fase = float(sx) / w - atan2f(sol.x, sol.z) / (2 * PI) + 2;
    }
    V ceu(V d) const {
        int x = int(w * (atan2f(d.x, d.z) * (1 / (2 * PI)) + fase)) & (w - 1);
        int y = std::clamp(int(acosf(sat(d.y)) * (h / PI)), 0, h / 2 - 1);
        V c = nuvens[y * w + x];
        return c * V(1.02f, 1.14f, 1.30f);
    }
    float textura(float x, float y) const { return piso[(int(x) & 2047) + ((int(y) & 2047) << 11)] * .0112f; }
};
