# Desenvolvimento

Este documento explica como o port é construído, o que foi mudado no motor e
onde mexer. Para instruções do jogador, ver `LEIA-ME.txt`.

## Arquitetura

O `ps2-native-recomp` tem três camadas:

1. **Recompilador** — lê o ELF do PS2 (`SLUS_206.49`) e gera C++ equivalente
   (`games/cnk/patched/`). Esse código é derivado do jogo e **não** é versionado.
2. **Runtime** (`runtime/`) — reimplementa o hardware: GS (GPU), SPU (áudio),
   IOP (módulos de CD/DVD, pad, memory card), DMA, timers e kernel.
3. **Host** (`host/`) — janela, input, menu rápido, teclas, memcard, logs.

O port mexe só em `host/` e `runtime/`. O jogo em si continua sendo o ELF
original, traduzido na hora do build a partir da ISO do usuário.

### Pontos importantes do host

| Arquivo | Responsabilidade |
|---|---|
| `host/main.cpp` | argumentos, autostart, presses de boot, `fast_boot_until` |
| `host/window.cpp` | janela, título, `pace()` (fast boot/load), overlay, editor do pad |
| `host/quickmenu.cpp` | menu F1, páginas, desenho do controle, `draw_info` |
| `host/keymap.cpp` | leitura/gravação de `keys.ini` (teclas, `info`, `widescreen`) |

### Pontos importantes do runtime

| Arquivo | Responsabilidade |
|---|---|
| `runtime/src/system.cpp` | input do jogador, contadores de picture/refresh |
| `runtime/src/kernel.cpp` | `film_active()`, contadores do pace, VBlank |
| `runtime/include/ps2/bootpatch.hpp` | patch de boot do filme em memória |
| `runtime/include/ps2/system.hpp` | `Options::fast_boot_until` e APIs novas |

## O que o port mudou

### Widescreen

- 16:9 em janela e tela cheia, ligado por padrão.
- Persistido em `keys.ini` (`widescreen = on`); a opção do menu F1 grava.
- O release mantém a correção de proporção e o enquadramento 16:9.

### 60 fps

- O pace é limitado a 60 fps. Não existe "Speed" nem desbloqueio de fps no menu.
- `PS2_NO_LIMIT` continua sendo chave de desenvolvedor, fora do release.

### Filmes (Sofdec)

- O player do jogo não completa no runtime (issue upstream #199): decodifica
  alguns quadros e fica esperando um relógio que não chega.
- Solução: fazer o player responder "não consegui tocar", que é um caminho que o
  próprio jogo tem. O jogo segue direto para o menu.
- Na tradução, isso é o `patches/cnk-skip-movies.pnach` (`--pnach`).
- Em memória, `runtime/include/ps2/bootpatch.hpp` aplica o mesmo patch depois que
  o ELF de boot carrega, para o caminho em que o jogo é lido do ISO.
- `PS2_SKIP_INTRO=0` desliga o skip para depuração.

### Abertura direta no menu

- `host/main.cpp` agenda `auto_presses` (Cross, Down, Cross) nos frames certos
  para sair da cena de demonstração e responder ao aviso de "sem save".
- Se o memory card já tem save, o prompt não aparece e os presses são ajustados.
- Qualquer input do jogador cancela os presses automáticos.

### Fast boot

- `Options::fast_boot_until = 3200` quando o autostart está ativo.
- `pace()` não limita o fps até esse frame (ou até o jogador apertar algo).
- `PS2_FAST_BOOT=<frame>` força o valor para testes.
- Resultado medido: boot de ~50 s para ~13 s; menu estabiliza em ~59,4 fps.

### Fast load

- Loadings não são I/O: em headless o host roda a ~1,17 ms/frame. Em janela, o
  limitador de 60 fps fazia o loading durar ~14× mais.
- `host/window.cpp::pace()` detecta tela estática: mesma imagem por 8 refreshes
  (`pictures_shown`/`refreshes_run`) e nenhum filme ativo (`film_active()`).
  Nesse caso, roda sem throttle.
- Gameplay mostra imagem nova a cada refresh e continua a 60 fps.
- `film_active()` em `runtime/src/kernel.cpp` usa `g_film_refresh` e
  `pace::kFilmRefreshes` para não acelerar filmes/IPU.
- Resultado medido: `LOADING...` a ~405 fps; corrida a ~59,2–59,4 fps.

### Página de controles

- Desenho do controle em 600×600, mantendo proporção quadrada.
- Cores no estilo Joy2XControl: roxo = mapeado, verde = botão detectado,
  laranja com mira = sem mapeamento.
- D-pad e direções dos analógicos usam setas; L3/R3 continuam círculos.
- Nenhum botão do controle sai do modo; só mouse/teclado saem.
- `F4` liga o editor de marcas: arrastar move, botão direito restaura, soltar
  grava `padspots.ini`; `Tab`/`1`–`4` trocam a porta.

### Overlay de informações (F1)

- Entrada `On-screen info`: `off`, `fps`, `detailed`.
- Persistido em `keys.ini` (`info = off|fps|detailed`).
- Desenhado no canto superior esquerdo por `quickmenu::draw_info`.
- `detailed` mostra fps, CPU, GPU, memória e áudio, no mesmo estilo do título.

### Nome da GPU no título

- `ps2::gs::gpu::adapter_name()` guarda o nome reportado pelo adaptador.
- O título mostra `jogo | GPU | F1 = menu | fps...`; fallback para o renderer.

## Build passo a passo

### 1. Motor na base correta

```sh
git clone https://github.com/exoteric33/ps2-native-recomp.git
cd ps2-native-recomp
git checkout 4a9953e
git apply /caminho/para/repo/patches/cnk-port.patch
```

O patch foi gerado com `git diff origin/main..HEAD` e contém só texto.

### 2. Dependências

```sh
bash scripts/setup.sh --native-only
```

Baixa llvm-mingw, SDL2, wgpu, DXC e o resto. No Windows, o build usa
CMake/Ninja do Visual Studio BuildTools e o `bash` do Git.

### 3. Traduzir o jogo

```sh
bash scripts/port.sh cnk "/caminho/Crash Nitro Kart.iso" --native-only \
     --pnach "/caminho/para/repo/patches/cnk-skip-movies.pnach"
```

Gera `games/cnk/` (código traduzido, `vu1/`, `entries.txt`). **Não versionar.**

### 4. Empacotar

```sh
PS2_AVX2=0 bash scripts/pack_runner.sh cnk
```

Saída: `build/pack-cnk/ps2run.exe` + DLLs. Renomear para
`CrashNitroKart.exe` e copiar as DLLs para o pacote.

### 5. Testar

Ver `docs/TESTES.md`. O mínimo: boot até o menu, fast load, uma corrida a 60 fps.

## Variáveis de ambiente úteis

| Variável | Efeito |
|---|---|
| `PS2_FAST_BOOT=<frame>` | força o fast boot até o frame (teste) |
| `PS2_SKIP_INTRO=0` | desliga o patch de boot do filme |
| `PS2_AUTOSTART=0` | desliga os presses automáticos |
| `PS2_FRAME_LOG=<arquivo>` | grava tempo de cada frame |
| `PS2_NO_LIMIT` | tira o limite de fps (só desenvolvimento) |
| `PS2_GPU_BACKEND=vulkan\|dx12` | escolhe o backend |
| `PS2_DX12_COMPILER=fxc\|dxc` | escolhe o compilador de shader |

## Problemas comuns de build

- **`bash` não encontrado**: usar `C:\Program Files\Git\bin\bash.exe`.
- **Ninja/CMake não encontrados**: adicionar os caminhos do Visual Studio
  BuildTools ao `PATH`.
- **DXC ausente**: o `setup.sh` baixa; sem ele o Direct3D 12 não compila shader.
- **Tela preta ao entrar numa pista nova**: o recompilador está traduzindo um
  trecho novo; ele guarda o resultado e não repete.
- **FPS alto em tela estática**: é o fast load de propósito; gameplay volta a 60.
