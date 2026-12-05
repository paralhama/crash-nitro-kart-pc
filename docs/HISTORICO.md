# Histórico do desenvolvimento

## Fases

### 1. Port inicial

- Recompilação do ELF `SLUS_206.49` com `ps2-native-recomp`.
- Executável estático para Windows, leitura direta da ISO.
- Primeiro boot até o menu, sem os filmes (player Sofdec incompleto no runtime).
- Correções de estabilidade no runtime e no host.

Commits do pacote: `41d4828` (port nativo com ps2-native-recomp).

### 2. Ícone e abertura automática

- Ícone do executável.
- Início automático e abertura direta no menu.
- Build na base `4a9953e` do motor.

Commit: `6418a48`.

### 3. Página de controles

- Janela em 88% da altura da tela.
- Desenho do controle com destaque ao vivo dos botões.
- Primeira versão do menu com "Speed".

Commit: `34bedfa`.

### 4. Widescreen e 60 fps

- 16:9 em janela e tela cheia; widescreen ligado por padrão e persistido.
- Removido o "Speed"/desbloqueio de fps: o jogo fica em 60 fps.
- Abertura direta no menu, sem depender de save.
- Skip do filme por patch de boot em memória e por `--pnach`.
- Desenho novo do controle (600×600).

Commits: `3981647` (pacote) e `2ab9f39` (fonte).

### 5. Save na memória

- Com save no memory card, o jogo abre no menu sozinho, sem apertar nada.
- Sem save, os presses automáticos respondem ao aviso de "continue without save".

Commit: `58af1a8`.

### 6. Overlay, fast boot/load e GPU no título

- `On-screen info` no F1: `off`, `fps`, `detailed`.
- Fast boot: telas iniciais e cena de demonstração em fast-forward.
- Fast load: telas estáticas de `LOADING` rodam sem throttle, filmes não.
- Nome da GPU no título da janela (inclusive minimizada).
- Editor de marcas do controle com F4 e `padspots.ini`.
- Cores estilo Joy2XControl: roxo/mapeado, verde/detectado, laranja/sem mapa.
- Setas no D-pad e nos analógicos; L3/R3 como círculos.
- Nenhum botão do controle sai do modo de teste.

Commits: `e74d614` (pacote) e `159810e` (fonte).

## Decisões

- **Widescreen**: ligado por padrão; `--widescreen` vence; `keys.ini` guarda.
- **60 fps**: limite fixo; `PS2_NO_LIMIT` só para desenvolvimento.
- **Filmes**: pulados de propósito enquanto o player não estiver completo.
  O caminho é o mesmo que o jogo usa para filme ilegível.
- **Fast boot/load**: não é "aumentar o fps do jogo"; é não esperar em telas
  estáticas. Gameplay continua a 60 fps e filmes não são acelerados.
- **Controles**: o teste/mapeamento é para o jogador; nenhum botão do pad sai
  do modo. Só mouse/teclado saem.
- **Desbloqueio**: descartado. Não há cheat verificado para o SLUS-20649 e os
  13 mapas do multiplayer já estão disponíveis no jogo.
- **Decompilação**: estudada como projeto separado (`cnk-decomp`), mas está em
  0% de match byte-exato; não é caminho de curto prazo.

## Pesquisas descartadas

- **Unlock de mapas/personagens**: extração de `ASSETS.GFC`/`ASSETS.GOB` e
  procura de flags; nenhum endereço/cheat verificado. A ideia foi abandonada.
- **Acelerar loadings por I/O**: medido que o gargalo era o limitador de 60 fps,
  não o disco. A solução correta foi o fast-forward de telas estáticas.
