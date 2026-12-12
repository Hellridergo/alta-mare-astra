// Trilha e desenho de som da perseguição. Síntese original, sem arquivos de áudio de entrada.
// g++ -std=c++17 -O3 som.cpp -o som && ./som  (escreve som.wav, estéreo, 48 kHz)
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
using std::cos;
using std::exp;
using std::max;
using std::min;
using std::pow;
using std::sin;
using std::tanh;
constexpr int SR = 48000, N = 30 * SR;
constexpr double tau = 6.283185307179586, beat = 60. / 128;
double sq(double x) { return x * x; }
double frac(double x) { return x - floor(x); }
double sat(double x) { return std::clamp(x, 0., 1.); }
double ramp(double t, double a, double b) {
    double u = sat((t - a) / (b - a));
    return u * u * (3 - 2 * u);
}
double env(double t, double a, double b, double d) { return ramp(t, a - d, a + d) * ramp(t, b + d, b - d); }
double bell(double d, double w) { return 1. / (1. + sq(d / w)); }
double gain(double db) { return pow(10., db / 20); }
double s(double cycles) { return sin(tau * cycles); }
struct Random {
    uint32_t x;
    double operator()() {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        return x * (2. / 4294967296.) - 1.;
    }
};
struct LP {
    double a = 0, y = 0;
    LP(double hz) : a(1 - exp(-tau * hz / SR)) {}
    double operator()(double x) { return y += a * (x - y); }
};
struct BP {
    double b, c, d, u = 0, v = 0;
    BP(double hz, double q) {
        double w = tau * hz / SR, alpha = sin(w) / (2 * q);
        b = alpha / (1 + alpha);
        c = 2 * cos(w) / (1 + alpha);
        d = (alpha - 1) / (alpha + 1);
    }
    double operator()(double x) {
        double y = u + b * x;
        u = v + c * y;
        v = d * y - b * x;
        return y;
    }
};
struct Tube {
    std::array<double, 512> data{};
    int n, i = 0;
    double g;
    Tube(double hz, double feedback) : n(int(SR / hz + .5)), g(feedback) {}
    double operator()(double x) {
        double y = data[i];
        data[i] = x + g * y;
        i = (i + 1) % n;
        return y;
    }
};
struct Track {
    std::vector<float> l = std::vector<float>(N), r = std::vector<float>(N);
    void pan(int i, double x, double p) {
        p = std::clamp(p, -1., 1.);
        l[i] += float(x * sqrt(1 - p));
        r[i] += float(x * sqrt(1 + p));
    }
    // Réplicas não sincronizadas representam reflexos entre fachadas.
    // O filtro tira agudos das reflexões distantes.
    void room(double wet, double span = 1) {
        const double ms[] = {19.1, 28.7, 42.5, 61.8, 77.8, 126.1, 181.6, 247.4};
        for (int j = 7; j >= 0; --j) {
            int k = int(ms[j] * span * .001 * SR);
            double g = wet * (j % 3 == 2 ? -.95 : 1.) * pow(.78, j);
            LP filter(3600 - 240 * j);
            auto &src = (j % 2 ? l : r), &dst = (j % 2 ? r : l);
            for (int i = N - k - 1; i >= 0; --i) dst[i + k] += float(filter(src[i]) * g);
        }
    }
};
Track mix;
void add(const char* name, const Track& a, double db) {
    double e = 0, peak = 0;
    for (int i = 0; i < N; i++) {
        e += sq(a.l[i]) + sq(a.r[i]);
        peak = max(peak, max(fabs(a.l[i]), fabs(a.r[i])));
    }
    double rms = sqrt(e / (2 * N)), g = gain(db) / max(1.e-9, rms);
    fprintf(stderr, "%16s  RMS %5.1f  peak %5.1f dB\n", name, db, 20 * log10(peak * g));
    for (int i = 0; i < N; i++) {
        mix.l[i] += float(g * a.l[i]);
        mix.r[i] += float(g * a.r[i]);
    }
}

// Câmera e perspectiva acústica. A última tomada é um ponto fixo à beira da pista.
double air(double t) { return env(t, 12.5, 16.5, .22); }
double rear(double t) { return env(t, 4.5, 8.5, .15) + env(t, 24., 28., .19); }
double side(double t) { return env(t, 16.5, 20, .2); }
// Instantes em que os centros dos veículos atingem a câmera fixa.
constexpr double passagem[] = {28.8, 29.05916, 29.60592};
double pass(double t, double when, double scale) {
    double d = t - when;
    return 1 + ramp(t, 27.84, 28.16) * (scale * pow(bell(d, .145), .51) - 1);
}
double panPass(double t, double when) {
    return ramp(t, 27.92, 28.20) * (-.75 + 1.52 * ramp(t, when - .18, when + .18));
}
double doppler(double t, double when) {
    double v = (t - when) * 27.;
    return 1. / (1. + ramp(t, 27.96, 28.12) * (27. / 343.) * v / sqrt(13. + v * v));
}
double brake(double t) { return env(t, 10.41, 11.49, .16) + env(t, 20.96, 22.03, .14); }
double shift(double t) {
    double q = 0;
    for (double at : {1.89, 4.21, 7.21, 9.61, 13.02, 16.11, 18.66, 20.75, 23.56, 25.68, 28.09})
        q += bell(t - at, .061);
    return q;
}
double rpm(double t) {
    struct Point {
        double t, r;
    };
    static const Point key[] = {
        {0, 4200},     {1.83, 7120},  {2, 4890},     {4.14, 7350},  {4.33, 5110},  {7.15, 7200},  {7.34, 5360},
        {9.53, 7360},  {9.74, 5500},  {10.46, 6030}, {11.22, 3780}, {11.42, 5150}, {11.54, 4510}, {12.96, 7050},
        {13.13, 4920}, {16.05, 7210}, {16.23, 5170}, {18.59, 7300}, {18.81, 5390}, {20.67, 7020}, {20.90, 5000},
        {21.68, 3520}, {21.86, 5000}, {21.99, 4630}, {23.49, 7000}, {23.67, 4970}, {25.62, 7240}, {25.8, 5310},
        {28.03, 7260}, {28.23, 4810}, {30.05, 6610}};
    int i = 0;
    while (key[i + 1].t < t) ++i;
    double k = (t - key[i].t) / (key[i + 1].t - key[i].t);
    return key[i].r + (key[i + 1].r - key[i].r) * (.72 * k + .28 * ramp(k, 0, 1));
}
// Um coletor para cada bancada. Cada combustão envia uma onda de pressão e
// turbulência por tubos de comprimentos diferentes, com ressonância e atenuação.
struct Exhaust {
    double pressure = 0;
    Tube header, muffler;
    LP exhaust{2850}, low{48};
    BP body, steel;
    Exhaust(double k)
        : header(627 * k, .51), muffler(181 * k, -.49), body(137 * k, 1.47), steel(1150 * k, 2.23) {}
    double run(double ignition, double white) {
        pressure = pressure * .976 + ignition;
        double puff = pressure * (1 + .85 * white);
        double p = exhaust(puff);
        double wave = p + .47 * header(p) + .38 * muffler(p);
        wave -= low(wave);
        return tanh(1.62 * wave + .81 * body(wave) + .34 * steel(wave));
    }
};
void motor(int id) {
    bool hero = id == 0;
    Track out;
    Random rnd{uint32_t(105127 + id)};
    Exhaust l(hero ? 1.047 : .81), r(hero ? .924 : .77);
    LP rumble(112), jitter(10), turbulence(2350), cut(1800), soft(9400);
    BP intake(620, 1.6), pipe(164, 1.2), turbine(2170, 1.7);
    const double when = passagem[id];
    double cycle = 0, tick = 0;
    int old = -1;
    for (int i = 0; i < N; i++) {
        double t = i / double(SR), a = t - id * .17;
        double rev = hero ? rpm(t) : rpm(std::max(0., a)) * .688 + 142 * sin(3.1 * t + id);
        double rate = rev / 60 * doppler(t, when) * (1 + .0018 * s(t * 8.65) + .032 * jitter(rnd()));
        cycle += .5 * rate / SR;
        int fire = int(8 * cycle);
        bool left = (0x69 >> (fire % 8)) & 1; // V8, combustões alternadas fora de fase entre os coletores
        double hit = (fire != old) ? 1. + .115 * rnd() : 0.;
        old = fire;
        double x = l.run(left ? hit : 0, rnd()), y = r.run(!left ? hit : 0, rnd());
        double load = (1. - .68 * shift(a)) * (1. - .51 * brake(a));
        double noise = rnd();
        double grit = rumble(noise) * .6 + intake(noise) * .19 + turbine(noise) * .061;
        double shaft = .125 * s(cycle * 4 + .13 * s(8 * cycle)) + .084 * s(2 * cycle) + .041 * s(8 * cycle) +
                       .022 * s(16 * cycle);
        double tone = .52 * x + .265 * y + .38 * pipe(x + y) + shaft + grit * (1 + .48 * (x + y));
        tick = tick * .9992 + (rnd() > .99985 && shift(a) > .23 ? .8 : 0.);
        double burst = turbulence(tick * rnd());
        double v = tanh(1.34 * tone * load) + burst + .027 * s(35.7 * cycle + .7 * s(2 * cycle)) * (rev / 6900);
        double far = hero ? (air(t) * .9 + rear(t) * .32) : .51 + .42 * air(t) - .32 * rear(t);
        v += far * (cut(v) - v);
        v = soft(v);
        double vol = hero ? 1.08 - .71 * air(t) - .50 * env(t, 4.5, 8.5, .18) - .13 * env(t, 24., 28., .16) +
                                (.56 * ramp(t, 16.5, 19.7) - .38) * side(t)
                          : .58 + .71 * rear(t) - .38 * air(t) + (.88 - .64 * ramp(t, 16.5, 19.7)) * side(t) +
                                .47 * env(t, 20, 24, .23);
        double p = hero ? .16 * s(.25 * t) - .37 * side(t) : (id == 1 ? -.32 : .34) + .2 * s(.44 * t + id);
        double g = vol * pass(t, when, hero ? 1.68 : 2.22);
        p = p * (1. - ramp(t, 27.82, 28.1)) + panPass(t, when);
        out.pan(i, v * g, p);
        out.l[i] += .09 * (x - y) * g;
        out.r[i] -= .09 * (x - y) * g;
    }
    out.room(.18);
    add(hero ? "V8" : "Patrulha", out, hero ? -19.8 : (id == 1 ? -28.3 : -30.4));
}
// Duas sirenes. Modulação lenta e chamadas curtas, inclinação de frequência
// de acordo com o deslocamento relativo da câmera.
void sirene(int id) {
    Track out;
    double angle = 0, when = passagem[id];
    LP horn(3200), distant(1280);
    BP band(1040, 1.35);
    for (int i = 0; i < N; i++) {
        double t = i / double(SR);
        double cycle = .5 - .5 * cos(tau * (t / (id == 1 ? 5.33 : 6.26) + .08 + .46 * (id - 1)));
        double yelp = frac((t + id * .463) * 3.46 + .123 * s(.54 * t));
        double shortCall = ramp(yelp, 0, .33) * ramp(yelp, 1, .33);
        double mode = id == 1 ? env(t, 8.3, 10.08, .11) + env(t, 24.25, 26.2, .14)
                              : env(t, 1.2, 2.89, .15) + env(t, 16.6, 18.83, .21) + env(t, 21.9, 23.3, .16);
        double hz = (645 + 58 * id) * pow(1.96, (1 - mode) * cycle + mode * shortCall);
        angle += hz * doppler(t, when) * (1. + .017 * s(.225 * t + id) + .0034 * s(.933 * t)) / SR;
        double v = horn(tanh(1.77 * s(angle) + .27 * s(2 * angle + .15) + .32 * s(3 * angle + .51)));
        v += .55 * band(v);
        double amp =
            .72 + .51 * rear(t) + .20 * side(t) - .42 * air(t) + .13 * s(t * .52 + id) + .05 * s(t * 4.7);
        v += sat(1.22 - amp) * (distant(v) - v);
        double p =
            ((id == 1 ? -.33 : .38) + .20 * s(.22 * t + id)) * (1. - ramp(t, 27.8, 28.1)) + panPass(t, when);
        out.pan(i, v * amp * pass(t, when, 1.72), p);
    }
    out.room(.38, 1.2);
    add("Sinal", out, id == 1 ? -30.6 : -33.5);
}

void helicoptero() {
    Track out;
    Random rnd{1041};
    LP airLow(121), airMid(730), jitter(42), distant(1080);
    BP slap(117, 1.1), hush(318, 1.3), fuselage(63, 1.27);
    double phase = 0, tail = 0, turbine = 0;
    for (int i = 0; i < N; i++) {
        double t = i / double(SR);
        double k = 1. + .010 * s(.281 * t) + .021 * s(.16 * t + .97) + .034 * jitter(rnd());
        phase += 395. / 60 * k / SR; // 4 pás, 395 rpm
        tail += 2120. / 60 * k / SR;
        turbine += (1660 + 94 * s(t * .247)) * k / SR;
        double u = frac(4 * phase);
        double slapWave = (2.91 * exp(-sq((u - .126) / .043)) - 1.53 * exp(-sq((u - .204) / .073))) *
                          (1 + .36 * s(phase) + .24 * s(2 * phase + .45));
        double rotor =
            .49 * slap(slapWave) + .28 * fuselage(slapWave) + .085 * s(8 * phase) + .061 * s(4 * phase);
        double vv = airLow(rnd()) * 2.3 + .55 * hush(rnd()) + airMid(rnd()) * .26;
        double v = rotor + vv * (.68 + .36 * s(4 * phase) + .26 * slapWave + .16 * s(phase));
        v += .063 * s(2 * tail + .33 * s(4 * phase)) + .036 * s(4 * tail) + .017 * s(turbine) +
             .014 * s(turbine * 1.4);
        double vol = .34 + .13 * s(t * .123) + .66 * env(t, 12.41, 16.54, .47) + .23 * bell(t - 14.6, 1.1) +
                     .26 * bell(t - 3.2, 1.36);
        double p = .48 * s(.106 * t + .16) - .19 * air(t);
        out.pan(i, (v * .59 + .41 * distant(v)) * vol, p);
    }
    out.room(.17, 1.19);
    add("Rotor", out, -25.6);
}

void pista() {
    Track vento, freio;
    for (int h = 0; h < 2; h++) {
        Random rnd{uint32_t(1213 + h)};
        LP gust(93), road(790), wh(3720), lo(33), slip(1630), vib(23), grain(84);
        BP tread(278, 1.2), gravel(2820, 1.65), rubber(1340, 1.9);
        double ph = 0, q = 0;
        for (int i = 0; i < N; i++) {
            double t = i / double(SR);
            double x = rnd(),
                   flow = gust(x) * 1.7 + road(x) * .47 + .193 * tread(x) + .064 * gravel(x) + .052 * wh(x);
            double boom = 0;
            for (double at : {1.35, 3.37, 5.58, 7.48, 9.95, 11.79, 17.3, 19.52, 20.76, 21.83, 23.3, 25.37,
                              27.59, passagem[0], passagem[1], passagem[2]})
                boom += bell(t - at - .047 * h, .068);
            flow -= lo(flow);
            double g =
                .55 + .049 * sin(16.5 * t) + .12 * sin(2.3 * t) + .2 * side(t) - .34 * air(t) + .81 * boom;
            vento.pan(i, flow * g, h ? .91 : -.91);
            double a = (env(t, 10.47, 11.56, .19) + env(t, 20.96, 22.13, .22) + .3 * env(t, 2.72, 3.19, .16) +
                        .42 * env(t, 24.96, 25.5, .19));
            double v = vib(rnd()),
                   tone = (677 + 93 * h + 112 * s(t * .87) + 43 * s(t * 3.7) + 740 * v + 325 * grain(rnd()));
            ph += tone / SR;
            q += tone * (1.29 + .063 * s(t * 1.3)) / SR;
            double screech = .65 * slip(rnd()) + .22 * rubber(rnd()) + .23 * s(ph + .038 * s(q)) + .16 * s(q) +
                             .11 * s(2 * ph);
            freio.pan(i, screech * (.81 + .2 * s(t * 13.5) + 2 * v) * a, h ? .43 : -.48);
        }
    }
    freio.room(.32);
    add("Pneus", freio, -34.2);
    add("Pista", vento, -27.8);
}

// Partitura de 16 compassos em 4/4. O pulso grave cede espaço ao rotor
// durante o plano aéreo. As duas passagens finais permanecem em primeiro plano.
double hz(int note) { return 440 * pow(2., (note - 69.) / 12); }
void trilha() {
    Track drums, bass, riff, strings;
    Random rn{282211};
    const int roots[] = {28, 28, 24, 26, 28, 28, 29, 29, 24, 26, 28, 28, 29, 26, 28, 28};
    for (int j = 0; j < 16; j++) {
        int root = roots[j];
        double tempo0 = j * 4 * beat;
        for (int step = 0; step < 16; ++step) {
            if (j == 15 && step > 0) break;
            double start = tempo0 + step * beat / 4.;
            bool impact = (j % 4 == 0 || j == 15) && !step;
            bool kick = step == 0 || step == 8 || (step == 6 && j % 2) || (step == 11 && j >= 8) ||
                        (step == 14 && j % 4 == 3);
            bool snare = (step == 4 || step == 12);
            bool hat = (step % 2 == 0 || (j >= 9 && (step % 4 == 3 || j == 14)));
            bool pulse = step == 0 || step == 3 || step == 6 || step == 8 || step == 11 || step == 14;
            bool pluck = pulse || ((step == 2 || step == 10) && j >= 8);
            if (!snare && !kick && !hat && !pulse && !pluck) continue;
            double g = (.83 + .09 * rn()) * (1 - .53 * air(start));
            int note = root + 24;
            if (step == 6 || step == 14) note += 7;
            if (step == 3 || step == 11) note += 12;
            if ((j % 4) == 3 && step == 14) note += 1;
            if (!pulse) note += 19;
            LP fuzz(3400), stick(1260);
            BP shell(195, 1.3), metal(7120, 2.1), sn(1520, 1.15);
            int pos = int(start * SR);
            double r = hz(root), f = hz(note), p = .36 * rn();
            for (int k = 0; k < (impact ? 1.25 : .52) * SR && pos + k < N; ++k) {
                double t = k / double(SR);
                double env0 = 1 - exp(-t * 430);
                double drum = 0, white = rn();
                if (kick) {
                    double body = s(45 * t + 2.2 * (1. - exp(-47 * t)) + .319 * (1 - exp(-332 * t)));
                    drum += (1.28 * body + .58 * white * exp(-413 * t)) * exp(-12 * t) * min(1., t * 1320);
                }
                if (impact) {
                    drum += 1.11 * tanh(1.6 * s(40 * t + 1.84 * (1 - exp(-23 * t)))) * exp(-3.1 * t) * env0;
                    drum += (1.4 * shell(white) + .16 * stick(white)) * exp(-4.7 * t);
                }
                if (snare) {
                    drum += (.52 * s(175 * t + .62 * (1 - exp(-132 * t))) * exp(-32 * t) +
                             .57 * (fuzz(white) + .53 * sn(white)) * exp(-13.3 * t)) *
                            env0;
                }
                if (hat) drum += .18 * metal(white) * exp(-(step % 4 == 2 ? 27 : 97) * t);
                drums.pan(pos + k, drum * g, hat && !kick && !snare ? p : 0.);
                if (pulse) {
                    double v =
                        1.02 * s(r * t) + .55 * s(r * 2.003 * t) + .25 * s(3 * r * t) + .164 * s(6 * r * t);
                    double len = (step == 0 || step == 8) ? 5.7 : 9.95;
                    bass.pan(pos + k, tanh(v * 1.29) * env0 * exp(-len * t) * g, 0);
                }
                if (pluck) {
                    double phase = f * t;
                    double y = .58 * s(phase + .18 * exp(-22 * t) * s(2 * phase)) + .37 * s(phase * 1.008) +
                               .18 * s(phase * .5);
                    double mult = (j < 4 ? .64 : (j < 8 ? .85 : 1.03));
                    riff.pan(pos + k, y * (1 - exp(-139 * t)) * exp(-12.5 * t) * g * mult, p);
                }
            }
        }
    }
    // Camadas de cordas sintetizadas por osciladores levemente desafinados.
    for (int voice = 0; voice < 6; voice++) {
        double a = 0, random = rn();
        LP pad(680);
        for (int i = 0; i < N; ++i) {
            double t = i / double(SR);
            int bar = min(15, int(t / (beat * 4)));
            int note = (voice / 2 == 0 ? roots[bar] + 12 : (voice / 2 == 1 ? 59 : (bar >= 10 ? 65 : 64)));
            a += hz(note) * (1 + .004 * random + .0016 * s(t * (4.3 + .3 * random))) / SR;
            double val = pad(s(a) + .4 * s(2 * a) + .29 * s(3 * a) + .2 * s(4 * a) + .14 * s(5 * a));
            double amp = (.45 + .46 * ramp(t, 5, 26) + .39 * air(t)) * (.67 - .21 * cos(tau * t / beat)) *
                         (1 + .15 * s(.63 * t + voice));
            strings.pan(i, val * amp * ramp(t, 29., 27.97), voice % 2 ? .83 : -.83);
        }
    }
    riff.room(.41, 2.85);
    strings.room(.38, 2.31);
    drums.room(.17, 1.43);
    add("Percussão", drums, -23.7);
    add("Subgrave", bass, -25.6);
    add("Pulsação", riff, -29.8);
    add("Cordas", strings, -32.7);
}
void writeFile() {
    FILE* f = std::fopen("som.wav", "wb");
    if (!f) {
        std::perror("som.wav");
        std::exit(1);
    }
    auto word = [&](uint32_t x) {
        fputc(x & 255, f);
        fputc((x >> 8) & 255, f);
    };
    auto dword = [&](uint32_t x) {
        word(x);
        word(x >> 16);
    };
    std::fwrite("RIFF", 1, 4, f);
    dword(36 + 4 * N);
    std::fwrite("WAVEfmt ", 1, 8, f);
    dword(16);
    word(1);
    word(2);
    dword(SR);
    dword(4 * SR);
    word(4);
    word(16);
    std::fwrite("data", 1, 4, f);
    dword(4 * N);
    // Filtro subsônico e compressão estéreo compartilhada. Limitador de pico
    // antecipado por 10 ms, recuperação mais lenta que os ciclos graves.
    LP left(25), right(25);
    double rms = 0, agc = 1;
    std::vector<double> peak(N);
    for (int i = 0; i < N; ++i) {
        double t = i / double(SR), l = mix.l[i], r = mix.r[i];
        l -= left(l);
        r -= right(r);
        rms += ((sq(l) + sq(r)) * .5 - rms) * .00053;
        double target = 1. / pow(max(1., rms / .055), .30);
        agc += (target - agc) * (target < agc ? .0022 : .00016);
        double g = .93 * agc * ramp(t, 0, .048) * ramp(t, 29.999, 29.64);
        mix.l[i] = float(g * l);
        mix.r[i] = float(g * r);
        peak[i] = max(fabs(l), fabs(r)) * g;
    }
    for (int i = N - 2; i >= 0; i--) peak[i] = max(peak[i], peak[i + 1] * .99965);
    Random rnd{85166};
    double lim = 1;
    for (int i = 0; i < N; ++i) {
        double desired = .78 / max(.78, peak[i]);
        lim = min(desired, lim + .00022 * (1. - lim));
        for (float c : {mix.l[i], mix.r[i]})
            word(uint16_t(int16_t(lround(c * lim * 32767 + .5 * (rnd() + rnd())))));
    }
    if (std::fclose(f)) {
        std::perror("som.wav");
        std::exit(1);
    }
}
} // namespace
int main() {
    motor(0);
    motor(1);
    motor(2);
    sirene(1);
    sirene(2);
    helicoptero();
    pista();
    trilha();
    writeFile();
    return 0;
}
