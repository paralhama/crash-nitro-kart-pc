# Roadmap

## Curto prazo

- **Mapas de neve/chuva**: o usuário relatou lentidão, mas ainda não catalogou
  quais pistas e em que momento. Quando houver uma lista, medir com
  `PS2_FRAME_LOG` e atacar o gargalo (provavelmente draw calls/GS, não I/O).
- **Revisar o teste de janela do editor do pad**: `work/test_pad_edit_window.ps1`
  travou; a lógica já está validada pelo teste unitário, falta o teste visual.
- **Checklist de release**: automatizar build + zip + teste de fumaça num script
  só, para evitar esquecer DLL ou documentação.

## Médio prazo

- **Filmes (Sofdec)**: acompanhar a issue
  [#199](https://github.com/exoteric33/ps2-native-recomp/issues/199). Quando o
  player ficar completo no runtime, remover o skip e testar as cutscenes.
- **Performance gráfica**: perfilhar shaders, batching e uploads; medir com
  `gpu_profile.py`/`speedcheck.py` do motor.
- **Menu**: polir textos, atalhos e persistência; manter o padrão de 60 fps.

## Longo prazo / separado

- **Decompilação nativa**: o `cnk-decomp` existe, mas está em 0% de match
  byte-exato (440 de 14.439 funções com corpo recuperado). É um projeto de anos;
  não é fork deste port. Se virar prioridade, o caminho é contribuir com o
  matching de funções e manter o port atual como referência de comportamento.
- **Assets soltos**: um loader nativo lendo pasta em vez de ISO é possível, mas
  o ganho de fps é pequeno (o gargalo não é I/O) e exige reescrever os
  carregadores do jogo. Baixa prioridade.

## Não fazer

- Não reintroduzir "Speed"/desbloqueio de fps.
- Não desbloquear mapas/personagens por cheat: não há código verificado e o
  multiplayer já tem os 13 mapas.
- Não distribuir ISO, assets ou código gerado do jogo.
