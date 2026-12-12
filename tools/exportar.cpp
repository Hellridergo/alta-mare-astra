// Uso pelo script gerar.py. O mesmo C++ do filme gera as três malhas.
// Cada registro leva o material e os três pares de posição e normal.
#include "carros.h"
#include "heli.h"
#include <cstdio>
#include <cstdlib>
#include <string>

int main(int argc, char** argv) {
    if (argc != 3) return 1;
    const std::string modelo = argv[1];
    const float t = std::stof(argv[2]);
    Mesh m;
    if (modelo == "esportivo")
        carro(m, false, t);
    else if (modelo == "viatura")
        carro(m, true, t, 1);
    else if (modelo == "helicoptero")
        heli(m, t);
    else
        return 1;

    static_assert(sizeof(float) == 4, "O formato de intercâmbio requer float de 32 bits");
    for (const Face& f : m.f) {
        auto vet = [](V v) { return V{-v.x, v.y, v.z}; };
        // Na câmera do filme, +X aparece à direita visto de trás.
        // No glTF a mudança da base para um sistema destro inverte X.
        const V a = vet(f.a), b = vet(f.b), c = vet(f.c);
        const V na = vet(f.na), nb = vet(f.nb), nc = vet(f.nc);
        const V cor = f.mat.albedo;
        float registro[23] = {float(f.mat.tipo),
                              cor.x,
                              cor.y,
                              cor.z,
                              f.mat.power,
                              a.x,
                              a.y,
                              a.z,
                              na.x,
                              na.y,
                              na.z,
                              b.x,
                              b.y,
                              b.z,
                              nb.x,
                              nb.y,
                              nb.z,
                              c.x,
                              c.y,
                              c.z,
                              nc.x,
                              nc.y,
                              nc.z};
        if (std::fwrite(registro, sizeof(registro), 1, stdout) != 1) return 2;
    }
    return std::fflush(stdout) == 0 ? 0 : 2;
}
