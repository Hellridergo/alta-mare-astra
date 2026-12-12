#!/usr/bin/env bash
# Alta Maré · renderização offline em C++17. Execute de qualquer pasta.
set -euo pipefail
cd "$(dirname "$0")"

uso() {
    cat <<'TXT'
bash gerar.sh quadro [0-719]   Salva um quadro PNG. O padrão é o 144, aos 6 s.
bash gerar.sh cameras          Salva o quadro 144 em dois ângulos.
bash gerar.sh som              Sintetiza os 30 segundos de áudio em WAV.
bash gerar.sh filme            Renderiza e codifica o curta completo em 4K.
bash gerar.sh compilar         Compila os dois programas, sem renderização.
Sem argumentos, gera o filme. Todas as saídas ficam em build/.
Variáveis opcionais: ANGULO=1 ativa a segunda câmera. RES=720 reduz a resolução.
TXT
}

modo=${1:-filme}
case "$modo" in
    -h|--help|ajuda) uso; exit 0 ;;
    quadro)
        n=${2:-144}
        if [[ ! "$n" =~ ^[0-9]{1,3}$ ]] || ((10#$n > 719 || $# > 2)); then
            echo "Informe um quadro entre 0 e 719." >&2
            exit 2
        fi
        n=$((10#$n)) ;;
    som|filme|compilar|cameras) if (( $# > 1 )); then uso >&2; exit 2; fi ;;
    *) uso >&2; exit 2 ;;
esac
case "${RES:-2160}" in
    2160) largura=3840; altura=2160; nome=4K ;;
    720)  largura=1280; altura=720; nome=720p ;;
    *) echo "Use RES=2160 ou RES=720." >&2; exit 2 ;;
esac
case "${ANGULO:-0}" in
    0|1) ;;
    *) echo "Use ANGULO=0 ou ANGULO=1." >&2; exit 2 ;;
esac
mkdir -p build

compilar_audio() {
    g++ -std=c++17 -O3 src/som.cpp -o build/som
}
audio() {
    compilar_audio
    (cd build && ./som)
}
preparar_ceu() {
    # O panorama é distribuído sem perdas e descompactado apenas quando necessário.
    if [[ ! -s build/ceu.hdr || assets/ceu.hdr.xz -nt build/ceu.hdr ]]; then
        xz -dc assets/ceu.hdr.xz > build/ceu.hdr.tmp
        mv build/ceu.hdr.tmp build/ceu.hdr
    fi
}
compilar_cena() {
    preparar_ceu
    local -a embree=()
    if [[ ! -f /usr/include/embree4/rtcore.h ]]; then embree=(-Ithird_party/embree); fi
    g++ -std=c++17 -O3 -march=native -ffast-math -fopenmp "${embree[@]}" src/filme.cpp \
        -l:libembree4.so.4 -o build/filme
}
if [[ "$modo" == som ]]; then audio; exit 0; fi
compilar_cena
if [[ "$modo" == compilar ]]; then compilar_audio; exit 0; fi

entrada=(-nostdin -v error -y -f rawvideo -pix_fmt rgb48le -s "${largura}x${altura}" -framerate 24 -i -)
quadro() {
    ./build/filme "$largura" "$altura" "$1" | ffmpeg "${entrada[@]}" -frames:v 1 -update 1 "build/$2.png"
    echo "build/$2.png"
}
case "$modo" in
    quadro) quadro "$n" "quadro-$n" ;;
    cameras)
        ANGULO=0 quadro 144 atras-das-viaturas
        ANGULO=1 quadro 144 frente-do-esportivo ;;
    filme)
        audio
        ./build/filme "$largura" "$altura" | ffmpeg "${entrada[@]}" -i build/som.wav \
            -filter_threads 3 -vf 'scale=out_color_matrix=bt709:out_range=tv:flags=lanczos+accurate_rnd+full_chroma_int,format=yuv420p10le' \
            -c:v libx265 -preset fast \
            -x265-params 'pools=2:frame-threads=2:vbv-maxrate=26000:vbv-bufsize=23000:crf=14:keyint=96:open-gop=0:aud=1:aq-mode=3' \
            -pix_fmt yuv420p10le -tag:v hvc1 -colorspace bt709 -color_trc bt709 -color_primaries bt709 \
            -c:a aac -b:a 256k -movflags +faststart -metadata title="Alta Maré | $nome" "build/Alta-Mare-$nome.mp4"
        ffprobe -v error -show_entries stream=codec_name,width,height,duration,nb_frames "build/Alta-Mare-$nome.mp4" ;;
esac
