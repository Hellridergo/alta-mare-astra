#pragma once
#include "mundo.h"
inline float elevado5(float x) { return x * sq(sq(x)); }
inline float satmax(float a) { return std::max(0.f, a); }
inline V haze(V c, float t) { return mix(c, V(.56f, .601f, .65f), t / (t + 445.f)); }
inline float hash01(unsigned i) {
    i ^= i >> 16;
    i *= 0x7feb352d;
    i ^= i >> 15;
    i *= 0x846ca68b;
    i ^= i >> 16;
    return float(i) * 2.3283064e-10f;
}
struct Pixel {
    V c;
    float z, mx, my;
    int id;
};
struct Filme : Cena, Texturas {
    int W, H;
    std::vector<Pixel> px;
    std::vector<V> out;
    std::vector<uint16_t> rgb;
    Filme(int w, int h) : W(w), H(h), px(w * h), out(w * h), rgb(w * h * 3) {}
    // Um raio refletido para a pintura, o metal e os vidros do comboio.
    V refletido(V p, V r) {
        RTCRayHit h = {};
        h.ray.org_x = p.x;
        h.ray.org_y = p.y;
        h.ray.org_z = p.z;
        h.ray.dir_x = r.x;
        h.ray.dir_y = r.y;
        h.ray.dir_z = r.z;
        h.ray.tnear = .009f;
        h.ray.tfar = 155;
        h.ray.mask = ~0u;
        h.hit.geomID = RTC_INVALID_GEOMETRY_ID;
        rtcIntersect1(mundo, &h);
        if (h.hit.geomID == RTC_INVALID_GEOMETRY_ID) return ceu(r) * 1.24f;
        const auto& f = face(h.hit.instID[0], h.hit.primID);
        V n = dot(f.na, r) < 0 ? f.na : -f.na;
        V c = f.mat.albedo;
        if (f.mat.tipo == LIGHT) return c * (f.mat.power * 1.65f);
        if (f.mat.tipo == WINDOW) c += V(.07, .11, .16);
        if (f.mat.tipo == LEAF) c *= .5f;
        return haze(c * (.37f + satmax(dot(n, sol)) * .90f), h.ray.tfar * .65f);
    }
    V ilumina(V p, V n, V d, float t, Mat m, bool mov, float vis) {
        Tipo tipo = m.tipo;
        V base = m.albedo;
        if (tipo == LIGHT) return base * (m.power * 3.8f + .36f);
        if (tipo == NEON) return base * m.power;
        float facing = sat(-dot(d, n)), ndl = dot(sol, n);
        V r = d + n * (2 * facing);
        float glint = sat(dot(sol, r)), fr = elevado5(1 - facing);
        V solQuente(1.47f, 1.26f, 1.01f);
        V ind = mix(V(.149f, .122f, .115f), V(.282f, .347f, .457f), sat(n.y * .69f + .42f));
        if (tipo == LEAF) {
            ndl = std::abs(ndl) * .87f + .21f;
            ind = V(.26, .32, .31);
            base = base * V(.75, .78, .65);
        }
        if (tipo == ASPHALT || tipo == LINE || tipo == CONCRETE) {
            float oc = 1;
            if (std::abs(p.x) < 10.f) {
                for (int i = 0; i < 3; i++) {
                    V q = p - centros[i];
                    if (fabsf(q.z) < 5 && fabsf(q.x) < 3) {
                        float x = sat((fabsf(q.x) - .6f) * .91f), z = sat((fabsf(q.z) - 1.59f) * .57f);
                        oc *= .16f + .84f * ease(sqrtf(x * x + z * z));
                    }
                }
            }
            float tex = textura(p.x * 212 + 4096, p.z * 212 + 65536);
            float coarse = textura(p.z * 58 + 32768, p.x * 61 + 4096);
            float intensity = sat(23 / (t + .1f));
            if (tipo == ASPHALT) {
                float laneX = fabsf(p.x) * .2580645f + .5f;
                float tire = fabsf(laneX - floorf(laneX) - .50f);
                float streak = 1 - .13f * sat(1 - 9 * fabsf(tire - .214f));
                base *= streak * (1.02f + .58f * (tex - 1) * intensity + .32f * (coarse - 1));
                base += V(.15f, .178f, .21f) * (.51f * fr * vis);
                base += V(.04f, .038f, .033f) * glint * glint * glint * glint * intensity;
            } else if (tipo == LINE)
                base *= sat(.98f + .48f * (tex - 1) * intensity + .19f * (coarse - 1));
            else
                base *= 1 + .21f * (tex - 1) * intensity + .16f * (coarse - 1);
            ind *= oc;
        } else if (tipo == WALL || tipo == BARK) {
            float tex = textura((p.x + p.z) * 127 + 65536, 32768 + p.y * 127);
            base *= 1 + .21f * (tex - 1) * sat(40 / t);
            ind *= .82f + .18f * sat(p.y * .18f);
        } else if (tipo == WINDOW) {
            float v = p.y * .324f;
            float ctr = fract((p.x + p.z) * .73f);
            float lumin =
                .56f + .42f * hash01(unsigned(4711 + int(p.y * .317f) * 31 + int((p.z + p.x) * .44f)));
            base *= lumin * (.57f + .4f * sat(2 * fract(v)) + .28f * sat(9 * (ctr - .72f)));
            V ref = mix(V(.10, .14, .19), V(.39, .59, .82), sat(.42f + r.y));
            return base * (.61f + .47f * vis) + ref * ((.068f + fr * .35f) * (.75f + .25f * vis) * lumin);
        }
        if (mov) {
            float occ = .48f + .52f * sat(p.y * 1.7f);
            ind *= occ;
        }
        V cor = base * (ind + solQuente * (vis * satmax(ndl)));
        if (tipo == RUBBER) cor += V(.052f, .057f, .068f) * (.018f + .25f * fr + .42f * sq(sq(glint)) * vis);
        if (mov && (tipo == PAINT || tipo == GLASS || tipo == CHROME || tipo == METAL)) {
            V env = refletido(p + r * .001f + n * .003f, r);
            if (tipo == PAINT) cor = mix(cor, env, .096f + .76f * fr);
            if (tipo == GLASS) cor = cor * .32f + env * V(.76f, .92f, 1.f) * (.134f + .46f * fr);
            if (tipo == CHROME) cor = env * .72f + cor * .067f;
            if (tipo == METAL) cor = cor * .64f + env * (.096f + .31f * fr);
            float a = sq(sq(sq(sq(glint))));
            cor += solQuente * (vis * (.23f * a * a + 6.8f * sq(sq(sq(sq(a))))));
        }
        // Cada pá ocupa só uma fração da exposição. Consulta-se a cena atrás dela.
        if (tipo == ROTOR) cor = mix(refletido(p + d * .02f, d), cor, .46f);
        return cor;
    }
    static float fract(float x) { return x - floorf(x); }
    // Grupos coerentes de 4 x 2 raios primários, seguidos por raios solares.
    void render(float t, int quadro) {
        atualiza(t);
        Cam cam = tomada(t), prev = tomada(t - .015f);
        V delta[5] = {{},
                      pos(t - .015f, 0) - pos(t, 0),
                      pos(t - .015f, 1) - pos(t, 1),
                      pos(t - .015f, 2) - pos(t, 2),
                      pos(t - .015f, 3) - pos(t, 3)};
        V rumo[3];
        for (int i = 0; i < 3; i++) rumo[i] = norm(pos(t + .045f, i) - pos(t - .045f, i));
#pragma omp parallel for schedule(dynamic, 1) num_threads(4)
        for (int y = 0; y < H; y += 2)
            for (int x = 0; x < W; x += 4) {
                alignas(32) int valid[8] = {-1, -1, -1, -1, -1, -1, -1, -1}, mask[8];
                RTCRayHit8 h;
                RTCRay8 sh;
                V dir[8], normal[8], p[8];
                const Face* fs[8];
                for (int k = 0; k < 8; k++) {
                    float xx = x + (k & 3) + .5f, yy = y + (k >> 2) + .5f;
                    V d = norm(cam.d * (W * cam.f) + cam.u * (xx - W * .5f) + cam.v * (H * .5f - yy));
                    dir[k] = d;
                    h.ray.org_x[k] = cam.o.x;
                    h.ray.org_y[k] = cam.o.y;
                    h.ray.org_z[k] = cam.o.z;
                    h.ray.dir_x[k] = d.x;
                    h.ray.dir_y[k] = d.y;
                    h.ray.dir_z[k] = d.z;
                    h.ray.tnear[k] = .035f;
                    h.ray.tfar[k] = 460;
                    h.ray.mask[k] = ~0u;
                    h.ray.time[k] = 0;
                    h.ray.id[k] = k;
                    h.ray.flags[k] = 0;
                    h.hit.geomID[k] = RTC_INVALID_GEOMETRY_ID;
                }
                rtcIntersect8(valid, mundo, &h);
                bool sombra = false;
                for (int k = 0; k < 8; k++) {
                    V d = dir[k];
                    V pt = cam.o + d * h.ray.tfar[k];
                    p[k] = pt;
                    if (h.hit.geomID[k] == RTC_INVALID_GEOMETRY_ID) {
                        mask[k] = 0;
                        fs[k] = nullptr;
                        continue;
                    }
                    auto& f = face(h.hit.instID[0][k], h.hit.primID[k]);
                    fs[k] = &f;
                    V n = norm(f.na + (f.nb - f.na) * h.hit.u[k] + (f.nc - f.na) * h.hit.v[k]);
                    if (dot(n, d) > 0) n = -n;
                    normal[k] = n;
                    mask[k] = dot(sol, n) > 0 || f.mat.tipo == LEAF ? -1 : 0;
                    sombra |= bool(mask[k]);
                    V o = pt + n * .0014f;
                    sh.org_x[k] = o.x;
                    sh.org_y[k] = o.y;
                    sh.org_z[k] = o.z;
                    sh.dir_x[k] = sol.x;
                    sh.dir_y[k] = sol.y;
                    sh.dir_z[k] = sol.z;
                    sh.tnear[k] = .0025f;
                    sh.tfar[k] = 180;
                    sh.mask[k] = ~0u;
                    sh.time[k] = 0;
                    sh.flags[k] = 0;
                    sh.id[k] = k;
                }
                if (sombra) rtcOccluded8(mask, mundo, &sh);
                for (int k = 0; k < 8; k++) {
                    int xx = x + (k & 3), yy = y + (k >> 2);
                    Pixel& pix = px[yy * W + xx];
                    int id = 0;
                    pix.z = h.ray.tfar[k];
                    if (fs[k]) {
                        if (h.hit.instID[0][k]) {
                            unsigned j = h.hit.primID[k];
                            id = 1 + (j >= cortes[0]) + (j >= cortes[1]) + (j >= cortes[2]);
                        }
                        V c = ilumina(p[k], normal[k], dir[k], pix.z, fs[k]->mat, id != 0,
                                      mask[k] && sh.tfar[k] > 0 ? 1.f : 0.f);
                        pix.c = haze(c, satmax(pix.z - 4));
                    } else
                        pix.c = ceu(dir[k]);
                    pix.id = id;
                    V q = p[k] + delta[id] - prev.o;
                    if (id >= 1 && id <= 3) {
                        V v = p[k] - centros[id - 1], e = rumo[id - 1];
                        float raio = id == 1 ? .345f : .426f;
                        float dy = v.y - raio, dz = dot(v, e);
                        dz -= copysignf(id == 1 ? 1.395f : 1.535f, dz);
                        if (fabsf(v.x * e.z - v.z * e.x) > .79f && dy * dy + dz * dz < sq(raio * .95f)) {
                            q += (V(0, dz, 0) - e * dy) * (.26f / raio);
                        }
                    } else if (id == 4 && fs[k]->mat.tipo == ROTOR) {
                        V v = p[k] - centros[3];
                        q += v.z < -5.65f ? V(0, -(v.z + 7.31f), v.y - .836f) * .57f
                                          : V(-v.z - .21f, 0, v.x) * .17f;
                    }
                    float scale = W * prev.f / std::max(dot(q, prev.d), .1f);
                    pix.mx = (dot(q, prev.u) * scale + W * .5f - xx - .5f);
                    pix.my = (-dot(q, prev.v) * scale + H * .5f - yy - .5f);
                    if (quadro == 0 || quadro == 108 || quadro == 204 || quadro == 300 || quadro == 396 ||
                        quadro == 480 || quadro == 576 || quadro == 672)
                        pix.mx = pix.my = 0;
                }
            }
    }
};
