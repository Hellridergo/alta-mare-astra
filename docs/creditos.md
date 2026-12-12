[← Alta Maré](../README.md)

# Créditos e recursos

**Alta Maré** é um experimento independente de [Leo Candido](https://github.com/Hellridergo) no Codex com o GPT-6.3 Astra no Ultra. O nome do modelo e a configuração identificam a sessão informada pelo autor. A execução local da demo usa o código exportado.

A imagem de referência não é distribuída. A perseguição, os modelos e o desenho de som foram criados para esta cena. A comparação das câmeras, a variação de pintura, os GLBs estáticos e o player interativo foram preparados após o filme.

## Recursos de ambiente

A [Poly Haven](https://polyhaven.com/license) fornece os dois recursos externos de ambiente sob [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).

| Recurso | Arquivo usado no projeto |
| --- | --- |
| [Kloofendal 48d Partly Cloudy PureSky](https://polyhaven.com/a/kloofendal_48d_partly_cloudy_puresky) | [ceu.hdr.xz](../assets/ceu.hdr.xz), panorama de 4096 × 2048 pixels comprimido sem perdas |
| [Asphalt 02](https://polyhaven.com/a/asphalt_02) | [asfalto.bin](../assets/asfalto.bin), versão em tons de cinza de 2048 × 2048, com um byte por pixel |

## Bibliotecas e ferramentas

- [Intel Embree 4](https://www.embree.org/) acelera os testes de interseção. Os cabeçalhos da versão 4.3.3 provenientes do Debian estão em [third_party/embree](../third_party/embree), com [licença Apache 2.0](../third_party/embree/LICENSE) e [avisos de autoria](../third_party/embree/COPYRIGHT). O sistema fornece a biblioteca dinâmica.
- [FFmpeg](https://ffmpeg.org/) é executado separadamente para converter quadros e codificar áudio e vídeo. O repositório não inclui seu executável.
- A arte do título usa contornos tipográficos de Open Sans ExtraBold Italic e DejaVu Sans Mono Bold.

As licenças dos recursos de terceiros se aplicam aos componentes indicados. O autor ainda não definiu uma licença geral de redistribuição para o código e as mídias originais da demo.
