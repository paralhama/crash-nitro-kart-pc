# AGENTS.md — Port de Crash Nitro Kart para PC

## O que é este repositório

Port nativo de **Crash Nitro Kart** (PlayStation 2, `SLUS-20649`) para Windows.

Não é um emulador: o ELF do jogo é traduzido para C++ e compilado em x64 pelo
[ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp). O runtime
reimplementa o hardware do PS2 (GS, SPU, IOP) sobre Direct3D 12 / Vulkan e o áudio
do Windows.

Este repositório distribui **apenas** o executável, as DLLs, a documentação e os
patches. **Nenhum arquivo do jogo é incluído.** O usuário precisa da própria ISO
em `PUT_ISO_HERE/`.

## Base e patches

- Motor: `ps2-native-recomp`, commit base **`4a9953e`**
  (`Leave out the flush of VU0 macro operands that the unit's own arithmetic wrote`).
- Mudanças do port: `patches/cnk-port.patch` — 15 arquivos, só `host/` e `runtime/`.
- Patch de boot do filme: `patches/cnk-skip-movies.pnach`, aplicado com `--pnach`
  na tradução. O runtime também aplica o mesmo efeito em memória
  (`runtime/include/ps2/bootpatch.hpp`) quando o ELF original é bootado.

## Mapa dos arquivos

| Caminho | O que é |
|---|---|
| `CrashNitroKart.exe` | executável pronto (build estático, sem AVX2) |
| `dxcompiler.dll`, `dxil.dll` | compilador DXC para os shaders Direct3D 12 |
| `controle.bmp` | imagem da página de controles |
| `jogar.bat` | launcher: acha a ISO, abre o exe e mostra erros numa janela preta |
| `PUT_ISO_HERE/` | pasta onde o usuário coloca a ISO |
| `patches/cnk-skip-movies.pnach` | patch do player de filme (Sofdec) |
| `patches/cnk-port.patch` | todas as mudanças do port sobre o motor |
| `LEIA-ME.txt` | instruções para o jogador |
| `README.md` | apresentação do projeto (PT + EN) |

## Build (Windows)

Pré-requisitos: Git, Python 3, CMake/Ninja, llvm-mingw e DXC. O script do próprio
motor baixa o que falta:

```sh
git clone https://github.com/exoteric33/ps2-native-recomp.git
cd ps2-native-recomp
git checkout 4a9953e
git apply /caminho/para/repo/patches/cnk-port.patch
bash scripts/setup.sh --native-only
bash scripts/port.sh cnk "/caminho/Crash Nitro Kart.iso" --native-only \
     --pnach "/caminho/para/repo/patches/cnk-skip-movies.pnach"
bash scripts/pack_runner.sh cnk
```

O resultado fica em `build/pack-cnk/ps2run.exe`. Para release:

- definir `PS2_AVX2=0` (o release não exige AVX2);
- renomear/copiar o exe como `CrashNitroKart.exe`;
- copiar as DLLs que o `pack_runner.sh` gerar ao lado do exe;
- testar com a ISO em `PUT_ISO_HERE/`.

O `port.sh` gera `games/cnk/` a partir da ISO. **Não commitar** `games/`,
`generated/`, `build/`, a ISO, saves, logs ou screenshots.

## Testes

Teste rápido de boot (headless, sem janela):

```sh
./build/pack-cnk/ps2run.exe --disc "PUT_ISO_HERE/Crash Nitro Kart.iso" \
    --frames 4200 --game-dir . --memcard test.ps2 \
    --frame-at 4000 --frames-dir shots
```

O frame 4000 deve mostrar o menu principal. Na janela, o título deve conter o
nome da GPU. Para os testes de fast boot/load e corrida, ver `docs/TESTES.md`.

## Convenções

- C++ do motor, comentários em inglês (padrão do `ps2-native-recomp`).
- Documentação em português.
- 4 espaços, sem tabs; linhas curtas, no estilo do arquivo vizinho.
- Nada de dependência nova sem necessidade: o release é um exe estático.
- Mexer em `host/` para janela/input/menu e em `runtime/` só quando o
  comportamento do hardware precisar mudar.

## Não faça

- Não adicionar ISO, assets extraídos, código gerado do jogo, saves ou logs.
- Não usar nome, logo ou arte oficial como se o projeto fosse oficial.
- Não desbloquear tudo por cheat: os 13 mapas do multiplayer já estão
  disponíveis no jogo; a pesquisa de unlock foi descartada.
- Não acelerar filmes/cutscenes junto com o fast-forward (o `film_active()`
  existe para isso).
