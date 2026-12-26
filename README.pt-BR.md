<p align="center"><img src="documentacion/cartel.jpg" alt="Freekstyle NX"></p>

<p align="center"><a href="README.md">English</a> | <a href="README.es.md">Español</a> | <b>Português</b> | <a href="README.fr.md">Français</a> | <a href="README.de.md">Deutsch</a> | <a href="README.it.md">Italiano</a></p>

# Freekstyle NX

Port nativo de **Freekstyle**, o jogo de motocross de PlayStation 2 de 2002, para Nintendo Switch. Não é um emulador: o programa do jogo é traduzido antes para C++ com o [PS2Recomp](https://github.com/ran-j/PS2Recomp), compilado para o processador ARM do Switch e executado sobre um runtime refeito, que desenha com a GPU do console.

Você entra com a sua cópia do jogo. Neste repositório não há nada do disco.

| ![A largada, com a luz verde](docs/img/salida.webp) | ![A tela inicial](docs/img/titulo.webp) | ![Escolher o piloto](docs/img/piloto.webp) |
|---|---|---|
| A largada, com a luz verde | A tela inicial | Escolher o piloto |
| ![A primeira descida](docs/img/bajada.webp) | ![Um Big Air](docs/img/salto.webp) | ![A decolagem](docs/img/vuelo.webp) |
| A primeira descida | Um Big Air | A decolagem |

## Situação

**Versão mais recente: 1.1.1, 25 de dezembro de 2026.** Corrige vários travamentos que deixavam a imagem parada, às vezes com a música tocando: ao sair de uma corrida, enquanto a parte seguinte carregava, no filme do circuito e no fim da corrida de demonstração que aparece quando ninguém mexe no menu principal. Também remove uma linha branca que piscava na borda de baixo da tela. Cada partida agora guarda o próprio registro, com data e hora, na pasta `logs`. Antes de sair, foi testada num console. O código dela está neste repositório.

| Versão | Data | O que traz |
|---|---|---|
| **1.1.1** (a mais recente) | 25 de dezembro de 2026 | • Corrige os travamentos ao sair de uma corrida, ao carregar a parte seguinte, no filme do circuito e ao deixar o menu principal parado<br>• Remove a linha branca que piscava na borda de baixo<br>• Um registro por partida, em `logs` |
| 1.1.0 | 24 de dezembro de 2026 | • Os Joy-Con vibram. Vem desligado: ligue em *Vibration*, nas opções do próprio jogo<br>• Console novo na tela de carregamento |
| 1.0.0 | 23 de dezembro de 2026 | • Primeira versão |

| Testado no console, no modo portátil | Ainda sem testar | Problemas conhecidos |
|---|---|---|
| • Menus, corridas e vídeos<br>• 50 quadros por segundo nas corridas, a 1024×768<br>• Música, efeitos e som dos vídeos<br>• Botões do Switch nos menus e na tela de carregamento | • O dock, em uma TV<br>• Todas as pistas e todos os pilotos | • O chão pode ficar estranho por um momento em alguns trechos<br>• Dois jogadores: o port só lê um controle |

## Como jogar

1. **Crie seu ZIP.** Abra **[alexmonroy69.github.io/Freekstyle-NX](https://alexmonroy69.github.io/Freekstyle-NX/?lang=pt)** e escolha o ISO do seu disco. A página verifica, junta o port e entrega um ZIP. Tudo acontece no seu navegador; o ISO não é enviado para lugar nenhum.
2. **Extraia o ZIP na pasta switch.** É a pasta `switch` do cartão microSD. Deve ficar `switch/freekstyle/freekstyle.nro`.
3. **Segure R e abra qualquer jogo.** Assim o menu homebrew abre com toda a memória. Pelo álbum ele não inicia, porque ali a memória não é suficiente.
4. **Abra o Freekstyle.** Ao iniciar, você escolhe o idioma. Seus jogos salvos ficam nessa mesma pasta, dentro de `mc0`.

### Coloque no menu HOME

Com o [Sphaira](https://github.com/NaGaa95/sphaira), um menu homebrew gratuito, o Freekstyle ganha um ícone próprio ao lado dos seus outros jogos. Ele abre direto, sem segurar **R**. O ícone leva o logo original do jogo, que a página tira do seu ISO; se preferir outra imagem, troque na hora de criar o ZIP.

1. Baixe o [`sphaira.zip`](https://github.com/NaGaa95/sphaira/releases/latest) e copie o `sphaira.nro` para a pasta `switch` do cartão microSD.
2. Abra o menu homebrew segurando **R**, como sempre, e entre no Sphaira.
3. Na lista, selecione o Freekstyle, aperte **X** e escolha **Instalar atalho forwarder**.
4. Se disser que a instalação está desativada, escolha **Habilitar**.
5. Ali você pode trocar o ícone por uma imagem sua. Quando estiver pronto, escolha **Criar forwarder**.

> [!WARNING]
> O Sphaira avisa que instalar aplicativos pode levar a um banimento pela Nintendo. Este passo é opcional: o jogo funciona do mesmo jeito pelo menu homebrew.

Não mova a pasta depois: o ícone procura o jogo em `switch/freekstyle`. Para atualizar, substitua o `freekstyle.nro` ali mesmo. No Switch 2, o Sphaira não deixa instalar.

## Do que você precisa

- **Um Switch que abra homebrew.** Com custom firmware. Testado com o Atmosphère.
- **Sua cópia europeia do jogo.** Em um arquivo ISO. É a SLES-50753; a versão dos Estados Unidos não serve.
- **1,4 GB livres.** No cartão microSD, e o mesmo tanto no aparelho em que você salvar o ZIP.

### Por que só essa versão

A tradução está presa, endereço por endereço, a um executável específico. As outras edições, inclusive a dos Estados Unidos, têm o código organizado de outra forma e não servem.

| Executável | `SLES_507.53` |
|---|---|
| Tamanho | 1.354.088 bytes |
| SHA-256 | `4f12189b803fa650a08c9137fa369b64662bac2f75dacf37e37a4563768a11fd` |

O jogo está em inglês, espanhol, alemão, francês e italiano, os cinco idiomas do disco europeu. Você escolhe ao iniciar. Ele não tem português.

## O que muda em relação ao PS2

| | PS2 | Freekstyle NX |
|---|---|---|
| Resolução | 512×256 | Até 1024×768 no modo portátil e 1536×1024 no dock |
| Velocidade nas corridas | Até 50 quadros por segundo | 50 quadros por segundo, medidos no modo portátil |
| Imagem | 4:3 | Ocupa toda a tela 16:9, ou fica em 4:3 se você preferir |
| Botões na tela | PlayStation | Switch |
| Jogos salvos | Memory Card | A pasta `mc0` do cartão microSD |
| Capturas de tela | Não | Sim, apertando os dois analógicos |
| Jogadores | 1 ou 2 | 1 por enquanto |
| Vibração | Sim | Sim, desligada até você ligá-la nas opções do jogo |

## Controles

| Switch | O que faz |
|---|---|
| Analógico esquerdo ou direcional | Virar, e navegar pelos menus |
| B | Acelerar, e confirmar nos menus |
| Y | Turbo no chão; no ar, dar estilo à manobra |
| L, R, ZL, ZR | Manobras no ar, com uma direção |
| X | Voltar nos menus |
| + | Pausa |
| Apertar os dois analógicos | Salvar uma captura em `switch/freekstyle/capturas` |

## Opções

Elas ficam em `switch/freekstyle/opciones.txt`, uma por linha. Para jogar, você não precisa de nenhuma.

| Opção | O que faz |
|---|---|
| `FK_ASPECT=4:3` | A proporção original da TV |
| `FK_ESCALA=2x2` | Resolução fixa no modo portátil: `2x3`, `2x2`, `1x3`, `1x2` ou `0`, a original. Sem esta linha, o port escolhe conforme a carga do chip gráfico |
| `FK_ESCALA_TV=2x3` | O mesmo no dock, até `3x4` |
| `FK_BOTONES=0` | Botões do PlayStation na tela |
| `FK_CPU_MHZ=0` | Deixa o processador na velocidade do sistema. O port sobe para 1785 MHz enquanto o jogo está aberto e volta ao normal quando você fecha |
| `FK_GPU_MHZ=0` | O mesmo com o chip gráfico, que o port mantém em 460 MHz ou mais |

A lista completa, com as opções de depuração, está em [`documentacion/TECNICO.md`](documentacion/TECNICO.md) (em espanhol).

## O que há na pasta

| Arquivo | O que é |
|---|---|
| `freekstyle.nro` | O port |
| `SLES_507.53` | O executável do jogo, do seu disco |
| `FREEKDAT.PS2`, `SXDATA/` | Pistas, pilotos, música e vídeos, do seu disco |
| `MODULES/` | Os módulos de som e de controles do PS2, do seu disco |
| `opciones.txt` | As opções |
| `mc0/` | Seus jogos salvos |
| `capturas/` | Suas capturas |
| `logs/` | O registro de cada partida, com a data e a hora no nome. Anexe o da partida certa se for relatar um problema |

## Como foi feito

Não é um emulador. O programa do jogo é traduzido para C++ antes, uma única vez, e compilado para o processador do Switch. O que no PS2 era feito por chips separados agora é trabalho do port.

| Parte do PS2 | O que o port faz com ela |
|---|---|
| Processador principal | As 3.692 funções do jogo viram cerca de 1,47 milhão de linhas de C++ com o [PS2Recomp](https://github.com/ran-j/PS2Recomp). Elas saem do executável do seu disco e nunca são publicadas |
| Unidades vetoriais | Os pequenos programas que posicionam cada vértice da pista e animam os pilotos também são traduzidos para C++ |
| Chip gráfico | O port recebe as mesmas ordens de desenho e as executa no chip gráfico do Switch, em resolução maior |
| Chip de som | É emulado por inteiro, com suas 48 vozes e seu reverb, e roda os módulos de som do seu disco |
| Decodificador de vídeo | Foi escrito de novo para o Switch. Enquanto um vídeo passa, o jogo segue o relógio real, e assim o som não falha |
| Bibliotecas da Sony | 181 funções do kit de desenvolvimento do PS2 que o jogo traz dentro são trocadas por código escrito para o port |

Cada parte tem o seu núcleo: o código do jogo e o processador de entrada e saída ficam no primeiro, a unidade vetorial 1 no segundo e os gráficos no terceiro. O Switch deixa para os jogos três dos seus quatro núcleos.

### Como chegou a 50 quadros por segundo

Em outubro, uma corrida rodava no Switch entre 12 e 18 quadros por segundo. Em dezembro chegou a 50, e com mais resolução. Cada ganho de velocidade é comparado com a versão lenta e exata antes de entrar.

- Os laços da unidade vetorial são traduzidos em blocos inteiros, com os tempos já resolvidos.
- Cada vértice é convertido uma única vez e chega à GPU em blocos prontos.
- Cada tipo de desenho tem um shader sob medida, em vez de um só que pergunta tudo em cada ponto.
- A resolução sobe ou desce sozinha, conforme o tempo que a GPU leva em cada quadro.
- Ler a profundidade da imagem não para mais a GPU.

Ao ampliar a imagem, uma cor pode diferir da versão exata em um ou dois níveis de 255. Na resolução original são usados os programas exatos.

## Algo aparece errado, ou o jogo fecha

Abra uma [issue no GitHub](https://github.com/AlexMonroy69/Freekstyle-NX/issues) e anexe o registro daquela partida. Os registros ficam em `switch/freekstyle/logs`, e cada um tem no nome a data e a hora em que você abriu o jogo. Se houver outro arquivo com o mesmo nome terminado em `-fallo.txt`, anexe também. Diga em que pista você estava e se era no modo portátil ou no dock.

## Compile você mesmo

É preciso Linux (ou WSL2) com `git`, `cmake` 3.21 ou mais novo, `ninja`, `g++` 13 ou mais novo e os pacotes de desenvolvimento do X11 e do OpenGL.

```bash
git clone https://github.com/AlexMonroy69/Freekstyle-NX.git
cd Freekstyle-NX

# Versão de PC. A pasta é a que tem os arquivos do seu disco:
# SLES_507.53, FREEKDAT.PS2, MODULES e SXDATA
./build.sh /caminho/do/disco
./jugar.sh

# Versão de Switch, depois do build.sh. Precisa do devkitPro com
# switch-dev switch-sdl2 switch-mesa switch-glad switch-cmake
./build-switch.sh /caminho/do/microsd
```

O `build.sh` baixa uma versão fixa do PS2Recomp, aplica os patches de `runtime-patches/`, traduz o seu executável e compila o resultado. A primeira compilação completa leva cerca de meia hora com dois núcleos.

| Caminho | O que há |
|---|---|
| `recomp/` | Configuração do tradutor: mapa de funções, saltos indiretos e funções da biblioteca da Sony |
| `runtime-patches/` | Todas as mudanças feitas no runtime do PS2Recomp |
| `tools/` | Bancadas de teste, perfiladores e desmontadores |
| `docs/` | A página web |
| `documentacion/` | Notas técnicas, em espanhol |

### Traduzir a página

Cada idioma é um arquivo em `docs/idiomas/`. Para adicionar outro, copie um deles, traduza os textos sem mexer nas chaves e acrescente o código dele à lista e aos botões do começo de `docs/index.html`. Correções nos que já existem também são bem-vindas.

## Licença e aviso legal

O código deste repositório é software livre sob a **[Licença Pública Geral GNU, versão 3](LICENSE)**.

**Essa licença cobre somente o código-fonte próprio deste projeto e as modificações do runtime do PS2Recomp.** Os arquivos, o código, a música, os vídeos, a arte e as marcas do jogo original continuam sendo propriedade da **Electronic Arts** e da **Page 44 Studios**. Nenhum deles é incluído nem distribuído aqui, e cada usuário deve usar a sua própria cópia legal do jogo.

O executável do port leva o código do jogo traduzido, por isso é publicado trancado com uma chave calculada a partir do executável do seu próprio disco. Sem o disco, não é possível abri-lo.

Este é um projeto de fã, sem fins lucrativos. Não tem relação com a Electronic Arts, a Page 44 Studios, a Sony ou a Nintendo, nem apoio delas. Freekstyle e EA SPORTS BIG são marcas da Electronic Arts; PlayStation é uma marca da Sony; Nintendo Switch é uma marca da Nintendo.

## Créditos

Feito por **Alex Monroy**. Acompanhe o projeto no **[TikTok, @alex_monroy699](https://www.tiktok.com/@alex_monroy699)**.

Usa como base [PS2Recomp](https://github.com/ran-j/PS2Recomp), de ran-j e colaboradores (GPL-3.0), [raylib](https://github.com/raysan5/raylib), [SDL2](https://github.com/libsdl-org/SDL), [sse2neon](https://github.com/DLTcollab/sse2neon), [Mesa](https://www.mesa3d.org/) e devkitA64 e libnx, da [devkitPro](https://devkitpro.org/). A página usa a fonte [Archivo](https://github.com/Omnibus-Type/Archivo). O logotipo e os títulos usam a Filo NX, recortada a partir da Archivo para este projeto (as duas, OFL).
