# Testes

Os scripts usados durante o desenvolvimento ficam na pasta de trabalho
(`work/`), fora deste repositório. Abaixo está o que cada um verifica e os
resultados medidos. Para repetir, use a ISO do usuário e um memory card novo.

## 1. Boot até o menu (headless)

```sh
./build/pack-cnk/ps2run.exe --disc "PUT_ISO_HERE/Crash Nitro Kart.iso" \
    --frames 4200 --game-dir . --memcard test.ps2 \
    --frame-at 4000 --frames-dir shots
```

- Criar a pasta `shots` antes (o runtime não cria sozinho).
- `frame_04000.ppm` deve mostrar o menu principal (`ADVENTURE`, `SINGLE PLAYER`,
  `MULTIPLAYER`, ...).
- Converter com `ppm2png.py` para conferir.

Resultado: menu no frame 4000; boot completo em ~13 s no release.

## 2. Fast boot (janela)

- Abrir com memory card novo e capturar a janela a cada ~1,5 s.
- O menu deve aparecer por volta de 10–13 s, não em ~50 s.
- O fps do menu deve estabilizar em ~59,3–59,4.

Sinais no log: `[boot] ... fast until frame 3200`.

## 3. Fast load

```sh
PS2_FAST_BOOT=5000 ./build/pack-cnk/ps2run.exe ... --frames 6200 ...
```

- Navegar até uma corrida com `--press` (mesmos frames do autostart).
- A tela `LOADING...` deve rodar a ~405 fps (quase sem throttle).
- A corrida deve voltar a ~59,2–59,4 fps.

Cuidado: filmes/cutscenes **não** podem ser acelerados. O `film_active()` deve
ficar verdadeiro enquanto o decoder de vídeo recebe trabalho.

## 4. Corrida

- Entrar em uma pista (ex.: Inferno Island) e medir 20 s.
- Esperado: 59–60 fps estáveis, sem acelerar o jogo.

## 5. Página de controles

- Abrir o menu F1 → `Controllers`.
- Conferir:
  - D-pad e direções dos analógicos com setas;
  - L3/R3 com círculos;
  - roxo = mapeado, verde = botão apertado, laranja + mira = sem mapa;
  - apertar todos os botões do controle não sai da página;
  - sair só com mouse/teclado.
- `F4` liga o editor: arrastar move, botão direito restaura, soltar grava
  `padspots.ini`; `Tab`/`1`–`4` trocam a porta.

Teste unitário da lógica de edição: `work/test_pad_edit.cpp` (passa).

## 6. Overlay de informações

- F1 → `On-screen info`: alternar `off`, `fps`, `detailed`.
- O texto deve aparecer no canto superior esquerdo, sobre o jogo.
- `detailed` mostra fps, CPU, GPU, memória e áudio.
- O valor deve persistir em `keys.ini` (`info = ...`).

## 7. Título da janela

- Abrir em janela e esperar o gráfico iniciar (~8 s).
- O título deve conter o nome da GPU, ex.:
  `SLUS-20649 | NVIDIA GeForce RTX 2060 | F1 = menu | ps2-native-recomp ...`.
- Minimizar/restaurar não deve perder o nome.

## 8. Release empacotado

- Rodar o `CrashNitroKart.exe` do ZIP com a ISO em `PUT_ISO_HERE/`.
- Confirmar que chega ao menu, que o título mostra a GPU e que não falta DLL.
- Conferir que o ZIP não contém ISO, assets, saves, logs ou `games/`.

## Resultados de referência

| Teste | Resultado |
|---|---|
| Boot (janela, release) | ~13 s até o menu |
| Menu | 59,3–59,4 fps |
| `LOADING...` | ~405 fps (fast-forward) |
| Corrida (Inferno Island) | 59,2–59,4 fps |
| Frame 4000 headless | menu principal |
| Título após ~8 s | GPU correta |

## Observações

- Rodar headless é mais rápido que em janela; não comparar fps dos dois.
- O `PS2_FRAME_LOG` grava colunas:
  `frame wall_ms cpu_ms wait_window_ms wait_sound_ms shapes interpreted audio_ms`.
- Tela preta de alguns segundos ao entrar numa pista nova é tradução do
  recompilador na primeira vez; não é bug do port.
