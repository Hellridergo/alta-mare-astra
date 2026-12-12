[← Alta Maré](../README.md)　 /　 [Cena](cena.md)　 /　 [Áudio](audio.md)

# A garagem

| Esportivo | Viatura | Helicóptero |
|:---:|:---:|:---:|
| ![Esportivo](../media/esportivo-2.webp) | ![Viatura](../media/viatura.webp) | ![Helicóptero](../media/helicoptero.webp) |
| [Baixar GLB](../models/Esportivo.glb?raw=true) | [Baixar GLB](../models/Viatura.glb?raw=true) | [Baixar GLB](../models/Helicoptero.glb?raw=true) |

Os arquivos são poses estáticas no instante inicial. O filme calcula as malhas em C++. Os GLBs foram exportados depois para inspeção em visualizadores glTF 2.0. Eles não contêm o cenário nem as trajetórias.

| Modelo | Triângulos em C++ | Triângulos no GLB | Materiais |
| --- | ---: | ---: | ---: |
| Esportivo | 21.427 | 21.165 | 19 |
| Viatura 741 | 20.324 | 20.190 | 24 |
| Helicóptero | 11.194 | 10.932 | 21 |

O exportador descarta faces repetidas ou de área desprezível. A cena usa metros, com Y para cima e Z positivo à frente. A conversão inverte X para preservar a orientação na visualização. Os materiais de pintura, vidro e luz são aproximações. A iluminação do visualizador muda os reflexos.

## Como os volumes aparecem

- [carros.h](../src/carros.h) amostra o comprimento da carroceria, sua largura e o perfil do capô. A função `grade` une as faixas e `roda` monta pneus, aros, raios e freios.
- [heli.h](../src/heli.h) contém os perfis da fuselagem, da cobertura e da cauda. A função `casca` une as seções com triângulos.
- [letras.h](../src/letras.h) converte uma matriz de pontos em placas e inscrições geométricas.

## Exportar outra pose

Na raiz do repositório, use Python 3.9 ou mais recente e g++ com C++17. O exportador dispensa pacotes externos.

```bash
python3 tools/gerar.py --tempo 3.5 --saida build/pose-3500
```

O [script](../tools/gerar.py) compila [exportar.cpp](../tools/exportar.cpp) numa pasta temporária, lê os vértices gerados pelos mesmos cabeçalhos do filme e grava três GLBs. O tempo, entre 0 e 30 segundos, altera as peças móveis e as luzes localmente. Os veículos ficam centrados na origem. Se abrir todos no mesmo arquivo, afaste os objetos para evitar sobreposição.

Sem argumentos, o script gera os modelos em `build/modelos/`. Os arquivos distribuídos em [models](../models) permanecem intactos.
