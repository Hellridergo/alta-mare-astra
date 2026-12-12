#include "luz.h"
using Tempo = std::chrono::steady_clock;
#include "lente.h"
int main(int argc, char** argv) {
    int w = 3840, h = 2160;
    if (argc >= 3) {
        w = atoi(argv[1]);
        h = atoi(argv[2]);
    }
    if (w < 64 || h < 64 || w % 4 || h % 2) return 2;
    Filme f(w, h);
    for (int i = 0; i < (argc > 3 ? argc - 3 : 720); ++i) {
        int k = argc > 3 ? atoi(argv[3 + i]) : i;
        auto a = Tempo::now();
        f.render(k / 24.f, k);
        auto b = Tempo::now();
        revelar(f, k);
        auto c = Tempo::now();
        fprintf(stderr, "Quadro %03d  %d + %d ms\n", k,
                int(std::chrono::duration<double>(b - a).count() * 1000),
                int(std::chrono::duration<double>(c - b).count() * 1000));
        if (fwrite(f.rgb.data(), sizeof(uint16_t), f.rgb.size(), stdout) != f.rgb.size()) return 1;
    }
}
