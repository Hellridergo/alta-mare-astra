[← Alta Maré](../README.md)　 /　 [Áudio](audio.md)　 /　 [Modelos 3D](modelos.md)　 /　 [Créditos](creditos.md)

# Como a perseguição foi construída

O tempo é a entrada comum do filme. Em [filme.cpp](../src/filme.cpp), o quadro `k` representa `k / 24.f` segundos. O mesmo relógio determina onde cada veículo está, para onde a câmera olha e o que recebe luz. A montagem tem 720 quadros numerados de 0 a 719.

![Oito tomadas em ordem cronológica, da esquerda para a direita](../media/planos.jpg)

## As oito tomadas

Em [diretor.h](../src/diretor.h#L43), `tomada(t)` devolve posição, alvo, distância focal relativa à largura do quadro e rotação da câmera. Cada corte entra no primeiro quadro indicado abaixo. O fim de uma tomada marca o início da seguinte.

| Plano | Tempo | Primeiro quadro | Movimento |
| --- | --- | ---: | --- |
| 01 | 0 a 4,5 s | 0 | A câmera baixa acompanha o esportivo de frente. |
| 02 | 4,5 a 8,5 s | 108 | O ponto de vista passa para trás da segunda viatura. |
| 03 | 8,5 a 12,5 s | 204 | A câmera segue a traseira do carro no desvio das barreiras. |
| 04 | 12,5 a 16,5 s | 300 | O voo do helicóptero revela o traçado da avenida. |
| 05 | 16,5 a 20 s | 396 | O deslocamento lateral enquadra os carros de perfil. |
| 06 | 20 a 24 s | 480 | A câmera desce durante o segundo desvio. |
| 07 | 24 a 28 s | 576 | Uma viatura se aproxima do esportivo. |
| 08 | 28 a 30 s | 672 | A câmera fica junto à pista e gira para acompanhar a saída. |

**Ao editar um corte**, ajuste o instante em `tomada()`, a lista de quadros que reiniciam o desfoque em [luz.h](../src/luz.h#L225-L226), o relógio do [som](audio.md) e a lista de tomadas no [player](../demo.html). As luzes de freio e a fumaça também têm tempos explícitos em `carros.h` e `lente.h`.

## Do código ao pixel

1. **Geometria.** [mesh.h](../src/mesh.h) descreve posições, normais, faces e materiais. [rua.h](../src/rua.h), [cidade.h](../src/cidade.h) e [arvores.h](../src/arvores.h) montam o ambiente fixo. Os modelos dos veículos são construídos por funções de C++ a cada quadro. O renderizador não lê os arquivos GLB.
2. **Trajetória.** Em [diretor.h](../src/diretor.h), `longitude()` calcula o avanço, `lane()` faz a transição suave entre faixas e `pos()` desloca cada veículo no tempo e no espaço. O eixo Y representa altura e Z é o sentido do movimento. As distâncias estão em metros. A rotação dos pneus usa o avanço longitudinal dividido pelo raio. As trajetórias são animadas por curvas, sem simulação de dinâmica veicular.
3. **Interseções.** [mundo.h](../src/mundo.h) mantém a estrutura de busca da cidade e reconstrói apenas a parte móvel. O Intel Embree 4 acelera os testes de interseção dos raios com os triângulos. O cenário tem 1.164.442 triângulos fixos. O esportivo, as duas viaturas e o helicóptero acrescentam 73.277, somando **1.237.719 triângulos**.
4. **Luz.** [luz.h](../src/luz.h) lança grupos de oito raios de câmera, consulta a visibilidade do sol e calcula um nível de reflexão nos materiais selecionados dos veículos. A tinta mistura a cor base com o ambiente refletido. A iluminação indireta é aproximada.
5. **Acabamento.** [lente.h](../src/lente.h) combina fumaça, oclusão, brilho, desfoque de movimento, resposta tonal e grão. O processo pode gerar cintilação em detalhes finos. O visual é de computação gráfica.
6. **Saída.** O programa escreve RGB de 16 bits por canal na saída padrão. [gerar.sh](../gerar.sh) envia esses dados ao FFmpeg, que junta a [trilha sintetizada](audio.md) e codifica o filme em HEVC de 10 bits, BT.709 SDR, com áudio AAC estéreo a 48 kHz. A prévia do repositório usa H.264 para ampliar a compatibilidade com navegadores.

## Laboratório de câmera

```bash
RES=720 bash gerar.sh cameras
```

O comando compara o quadro 144, com os mesmos carros, cenário e luz. A opção `ANGULO=1`, acrescentada depois da montagem, troca o ponto de vista pela câmera frontal. Também funciona para quadros isolados.

```bash
ANGULO=1 bash gerar.sh quadro 144
```

Em `tomada()`, procure `if (plano == 1)`. O primeiro vetor somado à posição do esportivo desloca a câmera. Troque o segundo componente de `.82f` para `2.0f` e repita o comando. A câmera sobe 1,18 m e continua apontada para o mesmo alvo.

## Instalação e conferência

Testado em Debian 13 x86-64. A compilação usa o compilador local com `-march=native`. Recompile em cada computador. O executável usa quatro threads na etapa principal. O filme e a prévia funcionam sem uma GPU dedicada.

```bash
sudo apt update
sudo apt install g++ libembree-dev ffmpeg xz-utils
bash gerar.sh compilar
ffmpeg -hide_banner -encoders | grep libx265
bash gerar.sh filme
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration build/Alta-Mare-4K.mp4
```

- **Biblioteca ausente.** O script procura `libembree4.so.4`. No Debian 13 também é possível usar `libembree4-4` com os cabeçalhos incluídos. Embree 3 é incompatível.
- **Texturas ausentes.** Preserve a pasta [assets](../assets). O script descompacta o panorama com o utilitário `xz` em `build/ceu.hdr` antes da primeira compilação da cena. As saídas vão para `build/`. O script ajusta o diretório de trabalho automaticamente.
- **Tempo e memória.** Um quadro em 4K exige mais memória que em 720p. Use `RES=720 bash gerar.sh quadro 144` antes de gerar o filme inteiro. O fluxo de pixels vai direto ao FFmpeg e dispensa armazenar centenas de imagens descomprimidas.
- **Comparação com o vídeo publicado.** A versão original em 4K reaproveitou a faixa AAC da primeira montagem. O script sintetiza essa faixa novamente. Compilador, CPU e versões dos codecs podem alterar os bytes do resultado.
