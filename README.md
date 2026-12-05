# Crash Nitro Kart — Port Nativo para PC

Recompilação nativa de **Crash Nitro Kart** (PlayStation 2, `SLUS-20649`) para
Windows, feita com o [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp).

Não é um emulador. O código do jogo é traduzido para C++ e compilado em código
nativo x64, que roda direto no seu PC.

**Este repositório não contém nenhum arquivo do jogo.** Você precisa da sua
própria cópia do disco de PS2.

---

## Como jogar

1. **Baixe o pacote** em [Releases](../../releases) (ou clone o repositório).
2. **Extraia** o ZIP em qualquer pasta.
3. Coloque a **sua ISO** dentro da pasta `PUT_ISO_HERE`:

   ```
   PUT_ISO_HERE\Crash Nitro Kart.iso
   ```

   Serve `.iso`, `.bin` ou `.img`. Se você já usa o PCSX2, pode usar a mesma ISO.

4. Dê **duplo clique em `CrashNitroKart.exe`**.

   (O `jogar.bat` faz a mesma coisa e mostra as mensagens numa janela preta,
   útil se algo der errado.)

O port lê a imagem direto do arquivo: nada é copiado, extraído nem enviado para
lugar nenhum. Não existe "instalação" nem primeira execução demorada.

---

## Controles

| Teclado | Controle | Ação |
|---|---|---|
| `W` `A` `S` `D` | direcional esquerdo | dirigir |
| `Espaço` / `E` / `Q` / `F` / `Shift` | botões | acelerar, frear, itens |
| `Esc` | `Start` | pausa |
| `F1` | — | mostra todos os comandos na tela |

Qualquer controle que o Windows reconheça funciona.

| Tecla | Ação |
|---|---|
| `F5` | save rápido |
| `F8` | carregar save rápido |
| `F11` | tela cheia |
| `F2` | estilo de imagem |

### Menu rápido

`Select + Start` no controle (ou `F1`) abre o menu rápido, que pausa o jogo:

| Entrada | O que faz |
|---|---|
| **Widescreen** | liga/desliga a tela 16:9 (ligado por padrão) |
| **Resolution** | 1x, 2x, 3x (1080p) ou 4x |
| **On-screen info** | `off`, `fps` (só o contador) ou `detailed` (fps, CPU, GPU, memória e som) |
| **Show keys** | lista os comandos |
| **Controllers: test and change keys** | mostra o desenho do controle, acende o botão pressionado e permite trocar as teclas |

Na página dos controles, `F4` liga um editor: arraste as marcas para
posicioná-las, o botão direito restaura e soltar grava em `padspots.ini`.

A janela abre com 88% da altura da tela, em 16:9 (widescreen ligado por
padrão). `F11` alterna para tela cheia, que também enche a tela. O título da
janela mostra o nome da placa de vídeo.

A abertura e os loadings rodam em fast-forward: avisos, logos e telas de
`LOADING` passam o mais rápido possível e o jogo chega ao menu em poucos
segundos. A corrida continua limitada a 60 fps.

O jogo também salva no memory card normalmente: o arquivo
`CrashNitroKart.ps2` fica ao lado do executável.

---

## Requisitos

- Windows 10 ou 11, 64 bits
- Placa de vídeo com **Vulkan** ou **Direct3D 12**
- Processador x64 (o build do release não exige AVX2)

Testado a **60 fps** num notebook com Core i7-9750H + GeForce RTX 2060,
CPU em torno de 20 %.

---

## Limitação conhecida: os filmes são pulados

Os vídeos `.sfd` (o intro, as aberturas e as cenas de pista) **não tocam**.

O player de vídeo do PS2 (Sofdec/CRI MWSFD, que está dentro do próprio jogo)
ainda não está completo no runtime usado por este port: ele decodifica uns 20
quadros, enche o buffer e fica esperando um relógio que nunca chega — a tela
preta fica para sempre.

Para o jogo não travar nisso, o port faz o player responder "não consegui
tocar", que é um caminho que o **próprio jogo** já tem para filme ilegível.
Com isso o jogo segue em frente e abre direto no menu.

O resto funciona: menus, seleção de personagem e pista, corrida, HUD, minimapa
e som.

Isso está reportado em
[exoteric33/ps2-native-recomp#199](https://github.com/exoteric33/ps2-native-recomp/issues/199).
Quando o player for corrigido no runtime, os filmes voltam a tocar.

---

## Problemas comuns

**"Nenhuma imagem de disco encontrada"**
A ISO não está em `PUT_ISO_HERE`, ou a extensão não é `.iso` / `.bin` / `.img`.

**A tela fica preta por alguns segundos ao entrar numa pista nova**
É normal: o port está traduzindo um trecho de código que ainda não conhecia.
Ele guarda o resultado e não repete depois.

**Fecha sozinho ou mostra erro**
Rode pelo `jogar.bat` e leia a mensagem na janela preta. O log também é gravado
na pasta `logs\`.

**Travou na tela de "NO SAVE FILE PRESENT"**
Use o direcional para escolher *CONTINUE WITHOUT SAVE* e confirme. Para criar um
save, escolha *YES*.

---

## Para desenvolvedores

Este repositório é o **port do Crash Nitro Kart**. O motor
[ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) entra como
dependência/crédito, não como o projeto.

- `AGENTS.md` — porta de entrada para quem (ou uma IA) for continuar o projeto.
- `DEVELOPMENT.md` — arquitetura, build, variáveis e decisões.
- `docs/HISTORICO.md` — o que foi feito em cada fase.
- `docs/TESTES.md` — como testar e resultados medidos.
- `docs/ROADMAP.md` — pendências.
- `patches/cnk-port.patch` — todas as mudanças do port sobre a base `4a9953e`.

O build vem do [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp):

```sh
bash scripts/setup.sh --native-only
bash scripts/port.sh cnk "/caminho/Crash Nitro Kart.iso" --native-only \
     --pnach cnk-skip-movies.pnach
bash scripts/pack_runner.sh cnk      # exe estático, um arquivo só
```

O `cnk-skip-movies.pnach` está em [`patches/`](patches/) e documenta a única
instrução alterada (com o raciocínio completo dentro do arquivo).

Detalhe importante: **`--patches` em tempo de execução não funciona para isso**.
Patch em memória não afeta código já traduzido; tem que ir pelo `--pnach`, que é
aplicado no ELF **antes** da tradução.

---

## Créditos

- [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) — de
  **exoteric33**: o recompilador e o runtime que fazem isso possível.
- [ps2-web-recomp](https://github.com/snuri00/ps2-web-recomp) — de **Samir Nuri**,
  a base sobre a qual o projeto acima foi construído.
- [cnk-decomp](https://github.com/yacalox-studios/cnk-decomp) — de
  **YacaloX-Studios**: documentação dos formatos de asset do jogo.

---

## Aviso legal

Este projeto **não distribui, hospeda nem incentiva a distribuição** de material
protegido por direitos autorais. O executável aqui presente é uma recompilação
do código do jogo feita para preservação e interoperabilidade, e **só funciona
junto com uma cópia legítima do jogo que você mesmo possui**.

Nenhum arquivo do jogo é enviado, baixado ou compartilhado por este repositório.

*Crash Nitro Kart* é uma marca da **Activision**. *PlayStation 2* é uma marca da
**Sony Interactive Entertainment**. Este projeto não é afiliado a nenhuma das
duas.

---

## English

A native PC port of **Crash Nitro Kart** (PS2, `SLUS-20649`), built with
[ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp).

No game data is included. You need your own copy of the disc: put your ISO in
`PUT_ISO_HERE` and run `jogar.bat` (Portuguese for "play"). The game also opens
by double-clicking `CrashNitroKart.exe`.

The quick menu (`Select + Start` or `F1`) has a widescreen toggle (on by
default), resolution (1x–4x), an on-screen info overlay (`off`, `fps` or
`detailed`), full screen and a controller test/remap page (`F4` edits the
mark positions). The port also presses the pad for you while the game boots
and fast-forwards the logos and loading screens, so it lands straight on the
main menu in a few seconds. Racing stays capped at 60 fps. The window title
shows the video card name.

Known limitation: the `.sfd` movies are skipped, because the game's Sofdec
player is not complete in the runtime yet (see
[#199](https://github.com/exoteric33/ps2-native-recomp/issues/199)). Everything
else — menus, track and character select, racing, HUD and sound — works.
