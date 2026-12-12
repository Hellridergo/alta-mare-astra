<p align="center">
  <img width="100%" src="media/alta-mare.svg" alt="Alta Maré · GPT-6.3 Astra no Ultra · Codex · C++17">
</p>

<p align="center">
  <strong><a href="media/alta-mare.mp4?raw=true">▶ Assistir com som · 30 s</a></strong> &nbsp; · &nbsp;
  <a href="https://github.com/Hellridergo/alta-mare-astra/archive/refs/heads/main.zip">Baixar o projeto</a> &nbsp; · &nbsp;
  <a href="#primeiro-quadro">Rodar em C++</a> &nbsp; · &nbsp;
  <a href="docs/cena.md">Bastidores</a> &nbsp; · &nbsp;
  <a href="docs/audio.md">Som</a> &nbsp; · &nbsp;
  <a href="docs/modelos.md">Modelos 3D</a>
</p>

<a href="media/alta-mare.mp4?raw=true">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="media/capa.jpg">
    <img width="100%" src="media/previa.webp" alt="Um esportivo vermelho cruza uma avenida entre palmeiras, seguido por duas viaturas e um helicóptero. Abrir o filme com som.">
  </picture>
</a>

# Alta Maré

**Uma perseguição de 30 segundos programada em C++17 com o GPT-6.3 Astra no Ultra, dentro do Codex.** A cena tem oito tomadas, 720 quadros e áudio estéreo sintetizado em código. A prévia acima reúne trechos do filme. O [MP4 completo](media/alta-mare.mp4?raw=true) tem som e resolução de 1280 × 720. O renderizador produz o original em 3840 × 2160.

**Para explorar sem compilar**, [baixe o ZIP do projeto](https://github.com/Hellridergo/alta-mare-astra/archive/refs/heads/main.zip), extraia a pasta e abra [demo.html](demo.html) no navegador. Dá para pular entre tomadas, trocar a câmera no sexto segundo e comparar duas pinturas do carro. O player funciona offline. A visualização de código do GitHub não executa a página. Para levar tudo em um único HTML, use `python3 tools/empacotar.py` e abra `build/Alta-Mare-Demo.html`.

## O pedido original

> Crie uma cena ultra realista de 30 segundos em c++ de uma perseguição inspirada na imagem

A referência foi um print de uma cena de GTA 6. A ideia era descobrir o que o modelo decidiria por conta própria com uma imagem e uma frase. O print serviu de referência visual e não faz parte dos arquivos do projeto.

No Codex, agentes trabalharam em paralelo nos veículos, no helicóptero, na cidade, na rua, na vegetação e no som. O programa monta a geometria em memória, posiciona as câmeras e calcula luz e reflexos na CPU. A produção do filme dispensou Blender e geradores de vídeo. O céu e a textura do asfalto vêm da [Poly Haven](docs/creditos.md).

Um detalhe está em [carros.h](src/carros.h#L80-L82). O código acende as luzes de freio das viaturas **0,18 segundo depois** das do esportivo. A 24 quadros por segundo, a diferença visível fica em torno de quatro quadros.

## O mesmo instante, duas câmeras

Aos seis segundos, procure a sombra entre os veículos na imagem de cima. A câmera extra, criada depois da montagem, revela o helicóptero no alto à direita. O relógio da cena está parado no quadro 144 nas duas imagens.

<p align="center"><img width="78%" src="media/cameras.jpg" alt="Duas vistas do quadro 144, por trás das viaturas e de frente para o esportivo."></p>

## Primeiro quadro

Ambiente testado em **Debian 13, x86-64**. O projeto usa CPU, C++17, OpenMP, Intel Embree 4, FFmpeg e XZ Utils. Não requer GPU, conta de IA ou chave de API. Com a pasta extraída, abra um terminal na raiz do projeto.

```bash
sudo apt update
sudo apt install g++ libembree-dev ffmpeg xz-utils
RES=720 bash gerar.sh quadro 144
```

Abra `build/quadro-144.png`. O modo de 720p acelera os testes. Sem a variável `RES`, o programa trabalha em 4K.

| Experimento | Comando | Resultado em `build/` |
| --- | --- | --- |
| Comparar as câmeras | `bash gerar.sh cameras` | `atras-das-viaturas.png` e `frente-do-esportivo.png` |
| Ouvir o desenho de som | `bash gerar.sh som` | `som.wav` |
| Inspecionar outro quadro | `bash gerar.sh quadro 64` | `quadro-64.png` |
| Gerar os modelos em GLB | `python3 tools/gerar.py` | `modelos/` |
| Renderizar o filme | `bash gerar.sh filme` | `Alta-Mare-4K.mp4` |

Os dois utilitários opcionais em `tools/` usam Python 3.9 ou mais recente. O script `gerar.sh` recompila os fontes e substitui saídas com o mesmo nome. A renderização completa exige FFmpeg com `libx265` e pode demorar. Comece com um quadro. Veja o [guia técnico](docs/cena.md) para detalhes de instalação, montagem e limites.

## Por dentro do esportivo

| Malha | Volume | Materiais |
|:---:|:---:|:---:|
| ![Triângulos](media/esportivo-0.webp) | ![Geometria sem pintura](media/esportivo-1.webp) | ![Carroceria pintada](media/esportivo-2.webp) |

As funções em [carros.h](src/carros.h) descrevem o perfil da carroceria ao longo do comprimento. As faixas de vértices formam uma malha com **21.427 triângulos** no esportivo. Os três [modelos estáticos](docs/modelos.md) podem ser baixados separadamente.

<details>
<summary><strong>Experimento · Trocar a cor sem refazer a trajetória</strong></summary>

Em [src/carros.h](src/carros.h#L73), substitua `0xcb2708` por `0x0a59be` no material da carroceria e execute `bash gerar.sh quadro 64`. Compare a faixa amarela refletida na lateral. A pintura muda, o cenário e o enquadramento permanecem.

<p align="center"><img width="75%" src="media/cores.jpg" alt="Detalhes do quadro 64 com o esportivo vermelho e azul."></p>
</details>

## Onde editar

| Quero mudar | Começar por |
| --- | --- |
| Os cortes, o trajeto ou o enquadramento | [diretor.h](src/diretor.h) · [Mapa das oito tomadas](docs/cena.md) |
| Carros e helicóptero | [carros.h](src/carros.h) · [heli.h](src/heli.h) · [mesh.h](src/mesh.h) |
| Avenida, fachadas, placas e palmeiras | [rua.h](src/rua.h) · [cidade.h](src/cidade.h) · [letras.h](src/letras.h) · [arvores.h](src/arvores.h) |
| Sombras, reflexos e efeitos de lente | [mundo.h](src/mundo.h) · [luz.h](src/luz.h) · [lente.h](src/lente.h) |
| Motores, sirenes ou música | [som.cpp](src/som.cpp) · [Guia de áudio](docs/audio.md) |
| Resolução e codificação | [filme.cpp](src/filme.cpp) · [gerar.sh](gerar.sh) |

---

**Experimento de [Leo Candido](https://github.com/Hellridergo)** · [Recursos, atribuições e licenças](docs/creditos.md)
