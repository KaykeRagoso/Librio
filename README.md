# Librio

Jogo de plataforma 2D em C11 com raylib, com arte e efeitos sonoros
procedurais originais.

Repositório: <https://github.com/KaykeRagoso/Librio>

## Requisitos

- CMake 3.16 ou superior.
- Um compilador C11.
- raylib instalada e disponível pelo CMake ou pelo `pkg-config`.

## Compilar e executar

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/librio
```

No Windows, execute `build\librio.exe` após a compilação. O projeto
procura primeiro uma instalação da raylib com suporte a CMake e, como
alternativa, usa `pkg-config`.

## Controles

- Menu: `ENTER` ou `ESPACO` para selecionar; setas ou `WASD` para navegar.
- Jogo: `A/D` ou setas para mover; `ESPACO`, `W` ou seta para cima para pular.
- Pausa: `ESC`; pressione `ENTER` ou `ESC` para retomar e `M` para voltar ao menu.
- Fase concluida: `ENTER` para avancar; apos a terceira fase, `ENTER` volta ao menu.
- Game over: `ENTER` reinicia; `M` volta ao menu.
- Menu principal: selecione **SAIR** ou pressione `ESC`.

## Recursos implementados

- Tres fases externas em `assets/levels/`, carregadas como mapas de tiles.
- Aceleracao, desaceleracao, pulo variavel, gravidade e colisao por eixo.
- Jogador pequeno/grande, dano com invulnerabilidade, vidas e respawn.
- Goombas e Koopas, pisao, casco chutavel e dano por contato.
- Moedas, blocos interativos, cogumelo, bandeira e pontuacao.
- Camera horizontal, HUD, pausa, conclusao de fase, vitoria e game over.
- Musica e efeitos sonoros sintetizados em tempo de execucao; nao requer arquivos
  de audio externos.

Os mapas usam `.` (vazio), `#` (chao), `B` (tijolo), `?` (moeda),
`!` (cogumelo), `P` (cano), `-` (plataforma), `o` (moeda), `g` (Goomba),
`k` (Koopa) e `F` (bandeira).
