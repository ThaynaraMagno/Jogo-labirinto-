# Labirinto 3D

Projeto final da disciplina de **Computação Gráfica** (2026-2), Prof. Davi Santos.
Desenvolvido em **C++ com OpenGL 2.1 (pipeline fixo) e GLUT**

> **Integrantes:** `Guilherme Gouveia Bezerra`, `Gustavo da Rocha`, `Thaynara Magno Rodrigues Fonseca`
> **Tema:** Jogo 3D em primeira pessoa

---

## 0. Conformidade com o enunciado do projeto

| Exigência do professor | Como é atendida |
|---|---|
| Todos os projetos em **OpenGL 2.1** | Somente pipeline **fixo**: `glBegin/glEnd`, display lists, `glLight*`, `glMaterial*`, `glFog*`. **Sem** shaders, VBO, VAO, FBO ou contexto *core*. O jogo imprime a versão no terminal ao iniciar. |
| Qualquer linguagem (preferencialmente C++) | **C++** |
| Todos os projetos **3D (nada de 2.5D)** | Geometria 3D real (paredes, piso, teto, robô articulado), câmera em perspectiva com olhar livre (esquerda/direita **e** cima/baixo), z-buffer e iluminação 3D. Não é *ray-casting* de mapa 2D. |
| Pelo menos **um elemento de cada atividade prática** | Ver tabela da seção 4 (Práticas 01 a 06) |
| Tema | **Jogo** (labirinto 3D em primeira pessoa) |
| Código comentado | Todos os arquivos têm cabeçalho explicando o módulo, e as partes principais têm comentários; os elementos de cada prática estão marcados com `[P01]`…`[P06]` |

---

## 1. O que o código faz

Um jogo de terror/exploração em primeira pessoa com **3 fases**, cada uma com um tema de iluminação diferente. O jogador está preso em um labirinto gerado a cada partida.

**Objetivo de cada fase:** coletar todas as **chaves** e chegar à **saída** antes que a bateria da lanterna acabe.

**Mecânica da bateria:**
- Começa em **100%** e gasta de 0,50 a 0,60% por segundo (conforme a fase) com a lanterna ligada.
- Quanto menor a carga, mais fraca fica a luz; abaixo de **15%** ela pisca e um bipe toca.
- A tecla `F` liga e desliga a lanterna para economizar bateria (desligada, não gasta).
- Ao chegar a **0%**, a lanterna **desliga sozinha**, as luzes do mundo se apagam aos poucos e, após 5 segundos, é **game over**: o jogador está perdido de vez.

### As 3 fases e suas iluminações

| Fase | Tema | Iluminação explorada |
|---|---|---|
| **1 – Catacumbas** | Tijolos, pedra e tochas | **Tochas de parede** (luz pontual quente, tremulando) + lanterna. Piso brilhante (especular). |
| **2 – Laboratório** | Painéis metálicos | **Neons coloridos** (ciano, magenta, verde) que pulsam, alguns **defeituosos** que piscam, e **luzes de emergência vermelhas** em pulsos giratórios. |
| **3 – Jardim sob a lua** | Sebes, grama, céu aberto | **Luz direcional da lua** (w = 0) + **vaga-lumes** que voam em laços, cada um uma luz pontual em movimento. Céu com estrelas e lua. |

**Outras mecânicas:**
- **Guardas-robô** articulados patrulham (1 nas fases 1 e 2, **2 na fase 3**). Encostar neles é game over.
- A saída tem luz **vermelha** enquanto está trancada e fica **verde** quando todas as chaves foram coletadas.
- **Minimapa** com neblina de exploração (só mostra o que já foi visitado).
- **Intro cinematográfica** em cada fase: a câmera sobrevoa o labirinto numa curva de Bézier.

### Visual e som
- Halos de luz (billboards com blend aditivo) nas tochas, neons, vaga-lumes, chaves e olhos dos guardas.
- Variação de tom por célula, vinheta nas bordas, neblina, brilho especular somado após a textura.
- **Sons sintetizados em código** (sem arquivos de áudio): clique da lanterna (ligar/desligar), chave coletada, passos, bipe de bateria fraca, vitória, derrota, ambiente de cada fase e **batimentos cardíacos + zumbido que aumentam quando o guarda se aproxima**.

### Controles

| Tecla | Ação |
|---|---|
| `W` `A` `S` `D` (ou setas ↑↓) | Mover |
| Mouse (ou `Q` / `E` / setas ←→) | Olhar ao redor (esquerda/direita) |
| Mouse para cima/baixo (ou `PageUp` / `PageDown`) | Olhar para cima/baixo |
| Clique esquerdo do mouse | Ligar/desligar a lanterna |
| `F` | Ligar/desligar a lanterna (igual ao clique) |
| `M` | Mostrar/esconder o minimapa |
| `N` | Ligar/desligar o som |
| `P` | Salvar captura de tela (`print_01.bmp`...) |
| `C` | Liberar/capturar o mouse |
| `ESPAÇO` | Pular a intro |
| `ENTER` | Próxima fase (após vencer) |
| `R` | Reiniciar a fase atual |
| `1` `2` `3` | Ir direto para a fase (útil na apresentação) |
| `ESC` | Sair |

---

## 2. Imagens do programa

| Fase 1 – Catacumbas | Fase 2 – Laboratório | Fase 3 – Jardim sob a lua |
|---|---|---|
| ![fase 1](imagens/fase1_jogando.png) | ![fase 2](imagens/fase2_jogando.png) | ![fase 3](imagens/fase3_jogando.png) |

| Intro fase 1 (Bézier) | Intro fase 2 (neons) | Intro fase 3 (vaga-lumes) |
|---|---|---|
| ![intro 1](imagens/fase1_intro.png) | ![intro 2](imagens/fase2_intro.png) | ![intro 3](imagens/fase3_intro.png) |

<!-- Para gerar novos prints durante o jogo, aperte P. Para automatizar:
     ./labirinto 2 --skip --shot imagens/fase2.bmp --t 2.0 -->

---

## 3. Como compilar e executar

### Dependências
- Compilador C++ (g++) e `make`
- OpenGL 2.1, GLU e GLUT (freeglut)
- `miniaudio.h` (já incluído na pasta; é uma biblioteca de **um único arquivo**, domínio público/MIT-0, [mackron/miniaudio](https://github.com/mackron/miniaudio)). Sem ele o jogo roda **sem som**.
- `stb_image.h` (já incluído; domínio público, [nothings/stb](https://github.com/nothings/stb)) para carregar as texturas

### Linux (Ubuntu/Debian) e WSL2
```bash
sudo apt-get update
sudo apt-get install g++ make freeglut3-dev
git clone https://github.com/ThaynaraMagno/Jogo-labirinto-
cd Jogo-labirinto-
make
./labirinto
```
Sem `make`: `g++ *.cpp -o labirinto -lGL -lGLU -lglut -ldl -lpthread -lm`

> A compilação do `audio.cpp` (que inclui o `miniaudio.h`) leva alguns segundos a mais na primeira vez.

### Windows (MSYS2, execução nativa)
1. Instale o [MSYS2](https://www.msys2.org/) e abra o terminal **MSYS2 UCRT64**.
2. Instale as ferramentas:
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-freeglut make
   ```
3. Vá até a pasta do projeto e compile:
   ```bash
   cd /c/caminho/do/projeto
   make
   ./labirinto.exe
   ```
   Sem `make`: `g++ *.cpp -o labirinto.exe -lfreeglut -lglu32 -lopengl32`
4. Para rodar com duplo clique, copie `libfreeglut.dll` de `C:\msys64\ucrt64\bin` para a pasta do `.exe` (ou adicione essa pasta ao PATH).

### macOS
```bash
make    # usa -framework GLUT -framework OpenGL
```

### Opções de linha de comando
```
./labirinto [1|2|3] [--skip] [--shot arquivo.bmp] [--t segundos]
```
`1|2|3` escolhe a fase, `--skip` pula a intro, `--shot` salva uma captura e fecha (usado para gerar os prints). `./labirinto --export-textures` regrava os arquivos de `texturas/`.

### Texturas
As texturas são carregadas de **arquivos de imagem** com `stb_image.h` (já incluído) a partir da pasta `texturas/` (`wall1.bmp`, `floor1.bmp`, `ceiling1.bmp`, ... `orb.bmp`). O `stb_image` aceita também `.png` e `.jpg`: para usar imagens suas, basta **substituir os arquivos mantendo o nome** (ou editar os nomes em `main.cpp`).

- Se um arquivo não existir, o jogo gera uma textura **procedural** no lugar e avisa no terminal (`[textura] ... PROCEDURAL`).
- Para recriar os arquivos padrão: `./labirinto --export-textures` (com a pasta `texturas/` já criada).
- O jogo precisa ser executado **na pasta do projeto** (para achar `texturas/`).

### Ajustes de jogo
`game.h` tem as constantes gerais. Os parâmetros de cada fase (tamanho, nº de chaves e guardas, consumo da bateria, cores e quantidade de luzes, neblina) ficam na tabela `LEVELS` em `levels.cpp`.

---

## 4. Elementos de cada atividade prática

| Prática | Elementos usados no projeto | Onde no código |
|---|---|---|
| **01 – Introdução ao OpenGL** | Primitivas (`GL_QUADS`, `GL_LINES`, `GL_POINTS`, `GL_TRIANGLE_STRIP`), double buffering (`GLUT_DOUBLE` + `glutSwapBuffers`), teclado, teclas especiais, **botão do mouse (`glutMouseFunc`)** e movimento do mouse, loop com `glutTimerFunc` | `main.cpp` (`main`, `display`, `keyboard`, `mouse`, `passiveMotion`, `timer`), `hud.cpp` (minimapa, vinheta) |
| **02 – Visualização 3D** | `gluLookAt` (câmera em 1ª pessoa, câmera da intro e do céu), `gluPerspective`, **hierarquia com `glPushMatrix`/`glPopMatrix`** (robô-guarda: corpo, cabeça, braços com ombro e cotovelo, pernas), transformações de modelagem | `main.cpp` (`display`), `entities.cpp` (`drawGuard`, `drawKeys`, `drawLamps`) |
| **03 – Visibilidade** | Z-buffer (`GL_DEPTH_TEST`, `GLUT_DEPTH`, `GL_DEPTH_BUFFER_BIT`) com oclusão correta; `glDepthMask(GL_FALSE)` para os halos translúcidos; coleta de objetos (chaves) | `main.cpp`, `lights.cpp` (`setupRenderState`), `entities.cpp` (`beginGlow`) |
| **04 – Iluminação e sombreamento** | **Lanterna (spot)** `GL_LIGHT0` presa à câmera (posição definida antes do `gluLookAt`, como em `movelight.c`), com cutoff, expoente e atenuação; **luzes pontuais** animadas (tochas, neons, alarmes, vaga-lumes); **luz direcional** (lua, `w = 0`); luz da saída com cor variável; luz ambiente por fase; materiais (especular, brilho, emissão); `GL_SMOOTH`; `GL_SEPARATE_SPECULAR_COLOR`; ligar/desligar luzes por tecla; escolha das 6 luzes mais próximas por quadro (o OpenGL só tem 8) | `lights.cpp` (todas as funções), `levels.cpp` (`updateLamps`) |
| **05 – Mapeamento de texturas** | `glGenTextures`/`glBindTexture`, `GL_REPEAT`, filtros mipmap, `gluBuild2DMipmaps`, `GL_MODULATE`, textura RGBA com alfa para os halos, **carregamento de imagens com `stb_image`** (como no Listing 1), coordenadas de textura nos quads e **esfera texturizada com `gluQuadricTexture` + `gluSphere`** (a saída) | `textures.cpp`, `maze.cpp` (`quadGrid`), `entities.cpp` (`drawExit`) |
| **06 – Curvas paramétricas** | **Curva de Bézier cúbica** (polinômios de Bernstein) como trajetória da câmera na intro de cada fase, com *ease in/out*; trajetórias paramétricas (senos/cossenos) dos vaga-lumes | `entities.cpp` (`bezier`), `main.cpp` (ramo `intro` de `display`), `levels.cpp` |

---

## 5. Principais problemas encontrados

1. **Só 8 luzes no OpenGL fixo.** A ideia de ter dezenas de tochas/neons esbarrou no limite de `GL_LIGHT0`–`GL_LIGHT7`. *Solução:* a cada quadro, ordenar as lâmpadas por distância ao jogador, ligar só as mais próximas nos slots livres e desligar as outras (*light culling*).
2. **Spotlight/tochas "borrados" ou invisíveis nas paredes.** A iluminação do OpenGL 2.1 é calculada **por vértice**, então um quad grande não recebia o brilho. *Solução:* subdividir cada face da parede em grade 6×6 (`quadGrid`).
3. **Lanterna não acompanhava a câmera.** A posição da luz é transformada pela matriz modelview no momento em que é definida. *Solução:* definir `GL_POSITION` e `GL_SPOT_DIRECTION` **antes** do `gluLookAt`, com a luz em `(0,0,0)` apontando para `(0,0,-1)`.
4. **Brilho especular "sumia" nas superfícies texturizadas.** Com `GL_MODULATE`, a textura multiplica o especular. *Solução:* `GL_LIGHT_MODEL_COLOR_CONTROL = GL_SEPARATE_SPECULAR_COLOR`, que soma o especular depois da textura.
5. **Halos ficavam cortados e escuros por trás das paredes.** Quads translúcidos escrevem no z-buffer. *Solução:* desenhá-los por último, com blend aditivo e `glDepthMask(GL_FALSE)`.
6. **Jogador travando nas paredes.** Testar colisão com X e Z juntos fazia o jogador "grudar". *Solução:* testar os eixos separadamente, com raio de colisão de 4 cantos (`freeAt`/`tryMove`).
7. **Mouse girando sozinho** ao recentralizar o cursor com `glutWarpPointer`, pois o warp gera novo evento. *Solução:* flag `ignoreWarp`.
8. **Texto/HUD afetado por luz e textura.** *Solução:* desligar `GL_LIGHTING`, `GL_TEXTURE_2D`, `GL_DEPTH_TEST` e `GL_FOG` antes do HUD.
9. **Colisão de nomes ao dividir em arquivos:** o *include guard* `MAZE_H` colidiu com a constante `MAZE_H`. *Solução:* renomear o guard.
10. **Áudio multiplataforma sem dependências.** Em vez de OpenAL/SDL, usamos `miniaudio.h` (um arquivo só) e sintetizamos os sons por fórmulas; o jogo continua funcionando sem placa de som.

---

## 6. O que pode ser melhorado (e como)

| Melhoria | Como fazer |
|---|---|
| **Sombras** (hoje as luzes atravessam paredes quando a normal permite) | Projeção de sombras planas, ou *shadow volumes* com stencil buffer |
| **Iluminação por pixel** | Exige shaders (GLSL), fora do escopo do OpenGL 2.1 do trabalho; alternativa: aumentar a subdivisão dos quads |
| **Mais luzes simultâneas** | Pré-calcular iluminação das paredes (*light map*) numa textura |
| **Guarda mais inteligente** | Perseguir o jogador com BFS/A* na grade quando ele entrar no campo de visão |
| **Pilhas de bateria** | Itens que recuperam parte da carga, criando um dilema de risco × recompensa |
| **Superfície de Bézier** | Usar `glMap2f`/`glEvalMesh2` para um objeto decorativo ou teto ondulado |
| **Mais itens texturizados** | Reaproveitar `gluQuadricTexture` (hoje só na saída) nas chaves e em outros objetos |
| **Áudio posicional** | Panorâmica e volume do guarda conforme a direção em relação ao jogador |
| **Mais fases e menu** | A tabela `LEVELS` já é extensível: basta acrescentar entradas |
| **Desempenho** | Já usa *display lists*; para mapas maiores, culling por distância ou VBOs |

---

## 7. O que cada integrante fez

### `Guilherme Gouveia`
- `maze.cpp`: geração do labirinto (DFS e BFS), posicionamento de chaves, saída e guardas, colisão
- `main.cpp`: lógica de jogo (estados, fases, vitória e derrota, **sistema de bateria**)
- `hud.cpp`: minimapa com neblina de exploração

### `Thaynara Magno`
- `lights.cpp` e `levels.cpp`: lanterna, luzes de cada fase (tochas, neons, alarmes, lua, vaga-lumes), seleção das luzes mais próximas, neblina
- `audio.cpp`: sons sintetizados (clique, chave, guarda por perto, ambiente)
- Câmera em primeira pessoa e entrada (teclado e mouse) em `main.cpp`

### `Gustavo da Rocha`
- `textures.cpp`: texturas procedurais e `stb_image`, textura do halo
- `entities.cpp`: curva de Bézier (intro), robô-guarda articulado (hierarquia), chaves, saída, halos aditivos, céu e lua
- `hud.cpp`: HUD, vinheta e título das fases

> Todos participaram da integração, dos testes, do README e da apresentação.

---

## 8. Estrutura do repositório

```
.
├── main.cpp          # estado global, lógica (update), render (display), entrada
├── game.h            # constantes, tipos e estado global compartilhado
├── maze.cpp/.h       # labirinto: geração (DFS), itens (BFS), colisão, geometria
├── levels.cpp/.h     # as 3 fases e a animação das luzes
├── lights.cpp/.h     # iluminação: lanterna, luzes da fase, lua, materiais, neblina
├── textures.cpp/.h   # texturas (stb_image ou procedurais) e halo
├── entities.cpp/.h   # Bézier, guardas, chaves, saída, lâmpadas, halos, céu
├── audio.cpp/.h      # sons sintetizados (miniaudio)
├── hud.cpp/.h        # HUD, vinheta, minimapa
├── miniaudio.h       # biblioteca de áudio (terceiros, um arquivo)
├── stb_image.h       # carregamento de imagens (terceiros, um arquivo)
├── texturas/         # imagens usadas como textura (.bmp; troque por .png/.jpg)
├── Makefile
├── README.md
└── imagens/          # prints usados no README
```

## 9. Referências
- Documentação OpenGL 2.1: https://registry.khronos.org/OpenGL-Refpages/gl2.1/
- *OpenGL Programming Guide* (Red Book)
- `stb_image.h`: https://github.com/nothings/stb (domínio público)
- `miniaudio.h`: https://github.com/mackron/miniaudio
- Material das aulas práticas 01 a 06 (Prof. Davi Santos)
