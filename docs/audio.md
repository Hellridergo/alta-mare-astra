# Áudio de Alta Maré

O programa `src/som.cpp` sintetiza os motores, as sirenes, o helicóptero, os ruídos da pista e a música. Ele roda independentemente do renderizador 3D e usa apenas a biblioteca padrão do C++17.

## Gerar e ouvir

Na raiz do repositório, compile com `g++` e execute dentro de `build/`. O programa grava `som.wav` no diretório de execução e substitui a versão anterior.

```sh
mkdir -p build
g++ -std=c++17 -O3 src/som.cpp -o build/som
(cd build && ./som)
```

O WAV tem 30 segundos, dois canais e 1.440.000 amostras por canal em PCM de 16 bits a 48 kHz. Abra `build/som.wav` no seu reprodutor ou use o `ffplay` do FFmpeg.

```sh
ffplay -nodisp -autoexit build/som.wav
```

## Ajustar o som de uma tomada

No plano aéreo, entre 12,5 e 16,5 segundos, os motores perdem força e o rotor ganha destaque. Para baixar o helicóptero em 3 dB no filme inteiro, procure `add("Rotor", out, -25.6)` em `helicoptero()` e troque `-25.6` por `-28.6`. Para diminuir o contraste entre o plano aéreo e os demais planos, diminua o fator `.66` em `.66 * env(t, 12.41, 16.54, .47)`. A função `add()` normaliza cada pista pelo nível RMS dos 30 segundos antes de misturá-la às demais.

Recompile, execute e ouça o trecho com um segundo de contexto antes e depois do plano.

```sh
ffplay -nodisp -autoexit -ss 11.5 -t 6 build/som.wav
```

## Sincronizar efeitos e música

Os tempos estão em segundos no próprio código de áudio. Se mudar a montagem do vídeo, ajuste também os eventos sonoros.

| Trecho | Onde editar |
| --- | --- |
| Trocas de marcha | `rpm()` interpola a rotação entre pontos de tempo e `shift()` reduz a carga do motor nas trocas. Ajuste os dois juntos. |
| Frenagens | `brake()` reduz a carga dos motores. Os intervalos de `env()` na variável `a` de `pista()` controlam o chiado dos pneus. |
| Passagem pela câmera | `passagem[]` define os instantes do esportivo e das duas viaturas, nessa ordem. Os valores controlam volume, posição estéreo e efeito Doppler. |
| Música | `trilha()` distribui 16 compassos de 4/4 a 128 BPM. Edite as notas MIDI de `roots[]` para mudar a linha de baixo mantendo os 30 segundos. |
