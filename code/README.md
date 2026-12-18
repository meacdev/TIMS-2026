<div align="center">

![header](https://capsule-render.vercel.app/api?type=wave&color=8B0000&height=220&section=header&text=TIMS-2026%20Mini-Sum%C3%B4&fontSize=48&fontColor=FFFFFF)

[![Typing SVG](https://readme-typing-svg.demolab.com/?font=Fira+Code&size=20&duration=3000&pause=1000&color=B8860B&center=true&vCenter=true&width=640&height=50&lines=Firmware+ESP32+para+Mini-Sum%C3%B4;Controle+Bluetooth+com+Bluepad32;Chamas+de+Anor+-+D%C3%BAnedain;Sangue+de+N%C3%BAmenor%2C+chama+de+Anor)](https://github.com/ricardoquesada/bluepad32)

![Platform](https://img.shields.io/badge/platform-ESP32-E7352C?logo=espressif&logoColor=white)
![Framework](https://img.shields.io/badge/framework-Arduino-00979D?logo=arduino&logoColor=white)
![Build](https://img.shields.io/badge/build-PlatformIO-F5822A?logo=platformio&logoColor=white)
![Language](https://img.shields.io/badge/language-C%2B%2B-00599C?logo=c%2B%2B&logoColor=white)
![Bluetooth](https://img.shields.io/badge/Bluetooth-Bluepad32-0082FC?logo=bluetooth&logoColor=white)
![License](https://img.shields.io/badge/license-MIT-2ea44f)
![Status](https://img.shields.io/badge/status-em%20desenvolvimento-yellow)

![Plataforma](https://img.shields.io/badge/espressif32-6.10.0-E7352C)
![Drivers](https://img.shields.io/badge/drivers-DRV8833%20%7C%20TB6612FNG-8B0000)
![Controle](https://img.shields.io/badge/controle-DualShock%204-003791?logo=playstation&logoColor=white)
![Compila](https://img.shields.io/badge/compila-sim-2ea44f)
![Testado no robo](https://img.shields.io/badge/testado%20no%20rob%C3%B4-pendente-orange)
![Last commit](https://img.shields.io/github/last-commit/meacdev/TIMS-2026)
![Repo size](https://img.shields.io/github/repo-size/meacdev/TIMS-2026)
![PRs welcome](https://img.shields.io/badge/PRs-welcome-brightgreen)

![Dunedain](https://img.shields.io/badge/D%C3%BAnedain-Rangers_of_the_North-2F4F2F?style=for-the-badge)
![Anor](https://img.shields.io/badge/Chama_de-Anor-B8860B?style=for-the-badge)

</div>

# TIMS-2026 — Mini-Sumô (Chamas de Anor / Dúnedain)

Firmware para robô **Mini-Sumô** controlado por gamepad Bluetooth, desenvolvido pela equipe **Chamas de Anor - Dúnedain** para o **Torneio Interno de Mini-Sumô 2026 (GEAR/UEA)**.

## Sumário

- [Visão geral](#visão-geral)
- [Arquitetura](#arquitetura)
- [Glossário da Terra-média](#glossário-da-terra-média)
- [Estrutura do firmware](#estrutura-do-firmware)
- [Hardware](#hardware)
- [Controles (gamepad)](#controles-gamepad)
- [Como colocar para funcionar](#como-colocar-para-funcionar)
- [Configuração rápida](#configuração-rápida)
- [Versões e dependências](#versões-e-dependências)
- [Roteiro de testes](#roteiro-de-testes)
- [Solução de problemas](#solução-de-problemas)
- [Ranking de controles recomendados](#ranking-de-controles-recomendados)
- [Segurança e boas práticas](#segurança-e-boas-práticas)
- [Roadmap](#roadmap)
- [Código dos Dúnedain](#código-dos-dúnedain)
- [Contribuindo](#contribuindo)
- [Agradecimentos](#agradecimentos)
- [Equipe](#equipe)
- [Licença](#licença)

## Visão geral

> *Do Norte vieram os guardiões silenciosos, que vigiam as estradas para que outros durmam em paz. Este robô é a nova patrulha.*

Este diretório contém o firmware (PlatformIO/ESP32) do robô mini-sumô. O controle é feito por **Bluetooth** usando a biblioteca [Bluepad32](https://github.com/ricardoquesada/bluepad32), com leitura de gamepad em tempo real e acionamento de dois motores DC.

### Principais recursos

- Controle Bluetooth via Bluepad32 (gamepads compatíveis)
- Direção no estilo *arcade* (acelerador + direção) com mistura e normalização de potência
- Modo **Turbo** pelo gatilho R2
- **Freio** imediato pelo L1
- Zona morta (*deadzone*) configurável para evitar drift dos analógicos
- Limite de potência configurável (normal/turbo)
- Failsafe: motores são freados ao perder sinal do controle ou em falha do driver
- Suporte a 2 drivers de motor (seleção por compilação):
  - `BOARD_DRV8833`
  - `BOARD_TB6612` (TB6612FNG)
- Logs de depuração pela serial (entrada e taxa de atualização)

## Arquitetura

> *As mensagens atravessam o ar como águias sobre as montanhas: o Bluepad32 as traz, e o `loop()` decide o que fazer com elas.*

O firmware roda em um único `loop()`, sem tarefas próprias do FreeRTOS e sem bloqueios. O Bluepad32 cuida do Bluetooth em segundo plano, e o `loop()` só lê os dados mais recentes e decide o que fazer com os motores.

```mermaid
flowchart LR
    GP["Controle (DualShock 4)"] -- Bluetooth --> BP["Bluepad32"]
    BP --> MS["MiniSumo.ino"]
    MS --> SAFE{"Sinal OK e sem falha?"}
    SAFE -- sim --> MIX["motorsMix"]
    SAFE -- não --> BRK["motorsBrake"]
    MIX --> DRV["Driver DRV8833 / TB6612FNG"]
    BRK --> DRV
    DRV --> M["Motores"]
```

### Ciclo do `loop()`

| Etapa | O que acontece |
|---|---|
| 1 | `BP32.update()` busca os dados mais recentes do controle |
| 2 | Lê analógicos, R2 e L1 |
| 3 | Verifica sinal (timeout de 200 ms) e falha do driver |
| 4 | Calcula a potência das rodas ou freia |
| 5 | Imprime a depuração (se ligada) e pausa por 1 ms |

## Glossário da Terra-média

> *Para quem prefere ler o código como uma crônica.*

| Peça do projeto | Apelido | O que faz |
|---|---|---|
| Bluepad32 | As Águias | Trazem as mensagens do controle pelo ar |
| `MiniSumo.ino` | O Conselho | Recebe tudo e decide o que fazer |
| `Motors.h` | A Cavalaria | Move as rodas do robô |
| `config.h` | O Livro de Ajustes | Guarda pinos e parâmetros |
| `platformio.ini` | O Mapa | Indica as terras (versões e dependências) do projeto |
| Failsafe | Os Portões | Fecham (freiam) quando o sinal se perde |
| L1 (freio) | O Escudo | Segura o robô no lugar |
| R2 (turbo) | A Carga | Libera os 100% de potência |
| `kDeadZone` | O Condado | Ignora pequenas agitações do analógico |

## Estrutura do firmware

> *Cada arquivo tem o seu ofício, como cada guardião tem o seu posto.*

```text
code/
├── src/
│   ├── MiniSumo.ino   # Loop principal, leitura do controle e lógica de segurança
│   ├── Motors.h       # Abstração de motores/mistura para DRV8833 e TB6612
│   └── config.h       # Pinos, parâmetros de controle e seleção da placa
├── platformio.ini     # Configuração do PlatformIO
└── README.md
```

## Hardware

> *O que é bem forjado resiste ao golpe.*

### Componentes base

- ESP32 (DevKit / `esp32dev`)
- Driver de motor: **DRV8833** *ou* **TB6612FNG**
- 2 motores DC (rodas do mini-sumô)
- Bateria adequada para motores + regulador para o ESP32
- Gamepad Bluetooth compatível com Bluepad32

### Pinagem

A pinagem é definida em [`src/config.h`](src/config.h) e também documentada em [`../eletronics/PINAGEM_ESP32.txt`](../eletronics/PINAGEM_ESP32.txt).

#### DRV8833 (padrão)

| Função | ESP32 |
|---|---:|
| Motor Esq. IN1 | 25 |
| Motor Esq. IN2 | 26 |
| Motor Dir. IN3 | 27 |
| Motor Dir. IN4 | 14 |
| Driver ENABLE (EEP) | 33 |
| Driver FAULT (ULT) | 32 |
| LED Verde | 18 |
| LED Vermelho | 19 |
| Buzzer | 4 |

#### TB6612FNG

| Função | ESP32 |
|---|---:|
| PWMA | 23 |
| AIN1 | 19 |
| AIN2 | 18 |
| PWMB | 22 |
| BIN1 | 21 |
| BIN2 | 4 |
| STBY | 5 |
| LED Verde | 25 |
| LED Vermelho | 26 |
| Buzzer | 14 |

> Os pinos de LED e buzzer já estão definidos em `config.h`, mas ainda não são usados pelo firmware (veja o [Roadmap](#roadmap)).

### Ligação elétrica

- Ligue o **GND** do ESP32 ao GND do driver.
- Alimente os motores por uma fonte separada do USB.
- Os pinos 5 e 14 podem oscilar durante o boot do ESP32.

### Esquemas e fluxogramas

- [Esquema DRV8833](../eletronics/ESQUEMA_DVR8833.png)
- [Fluxograma DRV8833](../eletronics/FLUXOGRAMA_DVR8833.jpg)
- [Esquema TB6612FNG](../eletronics/ESQUEMA_TB6612FNG.png)
- [Fluxograma TB6612FNG](../eletronics/FLUXOGRAMA_TB6612FNG_.png)

## Controles (gamepad)

> *O comando de um guardião é firme: poucas palavras e nenhuma hesitação.*

O firmware lê um gamepad no modo *gamepad* do Bluepad32 e mapeia os comandos conforme abaixo:

| Comando | Ação |
|---|---|
| Analógico esquerdo (eixo Y) | Acelerar / Ré (throttle) |
| Analógico direito (eixo X) | Direção esquerda / direita (steering) |
| R2 (gatilho) | Turbo (aumenta a potência máxima) |
| L1 | Freio (para os motores imediatamente) |

### Como usar o controle

1. Ligue o robô (ESP32 energizado e driver conectado corretamente).
2. Coloque o controle no modo de pareamento Bluetooth.
3. Aguarde a conexão (o log serial exibirá `Controle conectado` quando `kDebugEnabled = true`).
4. Use o **analógico esquerdo** para frente/trás e o **analógico direito** para virar.
5. Segure **R2** para ativar o turbo quando precisar de mais força/velocidade.
6. Pressione **L1** para frear imediatamente.

> Observações:
> - O firmware aceita **apenas 1 controle** por vez (`kMaxControllers = 1`).
> - Se o sinal do controle for perdido por mais de `200 ms`, os motores são freados automaticamente (failsafe).
> - O freio também é acionado em condição de falha do driver (no modo DRV8833, leitura do pino `FAULT`).
> - Sem o turbo a potência é limitada a 70%. O turbo liga quando o R2 passa de 200 (escala de 0 a 1023).
> - No DualShock 4, o modo de pareamento é ativado segurando **PS + Share** até a luz piscar.

## Como colocar para funcionar

> *Toda jornada começa com um primeiro passo. A nossa começa com um `git clone`.*

### Pré-requisitos

- [Visual Studio Code](https://code.visualstudio.com/)
- Extensão [PlatformIO IDE](https://platformio.org/install/ide?install=vscode)
- Cabo USB para o ESP32
- Driver USB do seu ESP32 instalado (quando necessário)

### Passo a passo

1. **Clone o repositório:**
   ```bash
   git clone https://github.com/meacdev/TIMS-2026.git
   cd TIMS-2026/code
   ```

2. **Abra a pasta `code/` no VS Code** (é o projeto PlatformIO).
   > Abra exatamente a pasta `code/`, e não uma pasta acima. Caso contrário a extensão não reconhece o projeto e o editor mostra erros falsos nos `#include`.

3. **Selecione a placa/driver de motor** em `src/config.h`:
   ```cpp
   #define BOARD_DRV8833
   // #define BOARD_TB6612
   ```
   > Defina **apenas uma** opção (`BOARD_DRV8833` ou `BOARD_TB6612`).

4. **Ajuste a pinagem e parâmetros** (se necessário) em `src/config.h`:
   - pinos do driver/LED/buzzer
   - inversão de motor (`kLeftInverted`, `kRightInverted`)
   - potência (`kLimitedPower`, `kTurboPower`)
   - zona morta (`kDeadZone`)

5. **Compile** com o botão **✓ Build** da barra azul (ou `pio run`).

6. **Conecte o ESP32 via USB** e faça o upload pelo PlatformIO:
   - `PlatformIO: Upload` (ou `pio run -t upload` no terminal)

7. **Abra o monitor serial** (115200 baud) para acompanhar os logs:
   - `PlatformIO: Serial Monitor` (ou `pio device monitor -b 115200`)

8. **Pareie o controle Bluetooth** e teste os movimentos com o robô suspenso (rodas fora do chão) antes do teste em pista.

### Build por CLI (opcional)

```bash
cd code
pio run
pio run -t upload
pio device monitor -b 115200
```

> Se o comando `pio` não for reconhecido, abra o terminal pela paleta do VS Code com **PlatformIO: Open PlatformIO Core CLI**, ou use o caminho completo: `~/.platformio/penv/bin/pio`.

## Configuração rápida

> *Afie a lâmina antes da batalha.*

Principais parâmetros em [`src/config.h`](src/config.h):

| Parâmetro | Padrão | Descrição |
|---|---:|---|
| `kMaxControllers` | `1` | Número máximo de controles aceitos |
| `kSignalTimeoutMs` | `200` | Tempo sem sinal para acionar failsafe |
| `kDeadZone` | `40` | Zona morta dos analógicos |
| `kLimitedPower` | `70` | Potência normal (0-100) |
| `kTurboPower` | `100` | Potência com turbo (0-100) |
| `kTurboTriggerThreshold` | `200` | Limiar do gatilho R2 para turbo |
| `kLeftInverted` / `kRightInverted` | `false` | Inverte o sentido de cada motor |
| `kDebugEnabled` | `true` | Habilita logs no serial |

> Na competição, coloque `kDebugEnabled` em `false`: escrever no serial pode atrasar o `loop()`.

## Versões e dependências

> *Fixe as versões como se fecham os portões: antes que o perigo chegue.*

| Item | Versão / origem | Observação |
|---|---|---|
| Plataforma | `espressif32@6.10.0` | Sem fixar a versão, a plataforma mais nova causa erro no `esptool` |
| Framework | Pacote do Bluepad32 em `platform_packages` | O Bluepad32 é um núcleo Arduino-ESP32 modificado, não uma biblioteca comum |
| Driver DRV8833 | [`shurillu/Cdrv8833`](https://github.com/shurillu/Cdrv8833) | Via `lib_deps` |
| Driver TB6612FNG | [`andrealombardo/L298N@^2.0.3`](https://github.com/AndreaLombardo/L298N) | Via `lib_deps` |
| Placa | `esp32dev` | ESP32 original |

> **Atenção:** o pacote do Bluepad32 usado hoje é um reenvio de terceiros apontando para a branch `main`. Se ele mudar, o projeto pode quebrar sem aviso. Fixar uma versão exata está no [Roadmap](#roadmap).
>
> O projeto usa a API de PWM do núcleo ESP32 2.x. Não atualize para o núcleo 3.x sem revisar o código.

## Roteiro de testes

> *Nenhum guardião parte sem antes testar o fio da espada.*

Faça sempre com o robô **suspenso**, sem as rodas no chão.

- [ ] Compila sem erros (`pio run`)
- [ ] Grava no ESP32 e o monitor serial mostra mensagens
- [ ] `Controle conectado` aparece ao parear
- [ ] Os analógicos mudam os valores `throttle=` e `steering=`
- [ ] `atualizacoes_por_s` mostra uma taxa de dados estável
- [ ] As duas rodas giram para a frente com o analógico esquerdo para cima
- [ ] Esquerda e direita estão corretas ao virar (senão, ajuste `kLeftInverted` / `kRightInverted`)
- [ ] R2 aumenta a potência de 70% para 100%
- [ ] L1 freia imediatamente
- [ ] Desligar o controle com as rodas girando freia os motores
- [ ] Só depois, teste no chão

## Solução de problemas

> *Até as melhores jornadas encontram estradas bloqueadas. Aqui estão os atalhos.*

| Sintoma | Causa provável | O que fazer |
|---|---|---|
| Erro `esptool ... source code cannot contain null bytes` | Plataforma sem versão fixa | Use `platform = espressif32@6.10.0` |
| `#include` com sublinhado vermelho no editor | O VS Code não abriu a pasta do projeto | Abra a pasta `code/` e rode **PlatformIO: Rebuild IntelliSense Index** |
| `config.h: No such file or directory` | Nome do arquivo com maiúscula diferente do `#include` | Padronize como `config.h` em todos os lugares |
| `pio: comando não encontrado` | O PlatformIO não está no PATH | Use **PlatformIO: Open PlatformIO Core CLI** |
| `Not a PlatformIO project` | Comando rodado na pasta errada | Entre na pasta `code/` (onde está o `platformio.ini`) |
| `Permission denied` ao gravar | Usuário sem acesso à porta serial | `sudo usermod -aG dialout $USER` e entre na sessão de novo |
| Trava em `Connecting...` | ESP32 não entrou em modo de gravação | Segure o botão **BOOT** durante o upload |
| Roda girando ao contrário | Fiação do motor | Troque `kLeftInverted` ou `kRightInverted` |
| Robô freia com o controle ligado | Controle envia dados só quando algo muda | Aumente `kSignalTimeoutMs` e confira `atualizacoes_por_s` |
| Motores não se mexem | Pino de falha em nível baixo (DRV8833) | Confira a ligação do pino 32 e se ele é mesmo o pino de falha |

## Ranking de controles recomendados

> *Escolha a arma com cuidado: é ela que responde ao seu braço.*

Ranking prático para uso com **ESP32 + Bluepad32** neste projeto (mini-sumô), considerando compatibilidade, latência/estabilidade da conexão, qualidade dos analógicos e facilidade de uso em competição.

| Posição | Controle | Recomendação | Por que usar |
|---:|---|---|---|
| 1 | **PS4 DualShock 4** | Melhor custo-benefício | Excelente compatibilidade com Bluepad32, boa conexão Bluetooth, analógicos precisos e gatilho R2 confortável para turbo. Fácil de encontrar e parear. |
| 2 | **PS5 DualSense** | Excelente | Ergonomia e analógicos de alta qualidade; conexão estável no Bluepad32. Ótima opção se já estiver disponível (geralmente mais caro que o DS4). |
| 3 | **Xbox One S / Series (Bluetooth)** | Muito bom | Ergonomia ótima e boa precisão. Funciona bem com Bluepad32 nos modelos Bluetooth; atenção para usar modelo com Bluetooth (não apenas wireless proprietário). |
| 4 | **8BitDo (modo compatível, ex.: Pro 2)** | Bom | Controles versáteis e confiáveis. Podem funcionar muito bem, mas o modo de pareamento/compatibilidade deve ser o correto para o Bluepad32. |
| 5 | **Nintendo Switch Pro Controller** | Bom (com ressalvas) | Boa construção e analógicos, mas o pareamento/comportamento pode variar mais dependendo do ambiente; geralmente menos prático que DS4/DualSense. |
| 6 | **Controles genéricos Bluetooth** | Uso básico | Podem funcionar, mas a qualidade dos analógicos, o mapeamento e a estabilidade variam bastante. Maior chance de drift e desconexões. |

### Critérios usados no ranking

- **Compatibilidade com Bluepad32** (emparelhamento e reconhecimento como gamepad)
- **Latência e estabilidade** da conexão Bluetooth
- **Precisão dos analógicos** (controle fino de direção/velocidade)
- **Ergonomia** (acesso rápido a R2/L1 durante a luta)
- **Disponibilidade/custo** para a equipe

> Para competição, prefira um controle com **analógicos firmes (sem drift)** e mantenha um **controle reserva já pareado/testado**.

## Segurança e boas práticas

> *Um guardião prudente vigia primeiro os próprios portões.*

- Teste sempre com o robô suspenso antes de colocar no chão.
- Confirme o sentido dos motores; ajuste `kLeftInverted`/`kRightInverted` se necessário.
- Valide o failsafe: desligue o controle e verifique se os motores param.
- Use bateria e fiação dimensionadas para o pico de corrente dos motores.
- Em DRV8833, mantenha o pino `FAULT` conectado para detecção de falha.

## Roadmap

> *Ainda há muita estrada pela frente.*

- [x] Comunicação com o controle via Bluepad32
- [x] Mistura de direção estilo *arcade*, turbo e freio
- [x] Failsafe por perda de sinal e falha do driver
- [x] Suporte a DRV8833 e TB6612FNG
- [x] Compilação com PlatformIO
- [ ] Teste completo no robô
- [ ] LEDs e buzzer de status (pinos já definidos)
- [ ] Confirmar o pino 32 (`ULT`) como pino de falha do DRV8833
- [ ] Definir o comportamento com o analógico parado (frear ou soltar)
- [ ] Fixar o pacote do Bluepad32 em uma versão exata
- [ ] Medir a latência real no robô

## Código dos Dúnedain

> *O que a patrulha promete antes de partir.*

1. **Vigie antes de agir.** Todo teste começa com o robô suspenso.
2. **Fale pouco, entregue muito.** Código simples, claro e sem números soltos.
3. **Mantenha os portões fechados.** Na dúvida, o robô freia.
4. **Não deixe ninguém para trás.** O que muda no código muda também neste README.
5. **Tenha sempre um plano reserva.** Controle reserva pareado e firmware gravado antes da luta.

## Contribuindo

> *Todo bom conselho precisa de muitas vozes.*

1. Faça um *fork* do repositório.
2. Crie uma branch para a sua alteração: `git checkout -b minha-alteracao`.
3. Compile antes de enviar (`pio run`) e, se possível, teste no robô.
4. Abra um *Pull Request* descrevendo o que mudou e por quê.

Mantenha as constantes em `config.h` (sem números soltos no código), funções curtas e nomes claros.

## Agradecimentos

> *Nenhum guardião caminha sozinho.*

- [Bluepad32](https://github.com/ricardoquesada/bluepad32), por trazer controles Bluetooth modernos para o ESP32
- [PlatformIO](https://platformio.org/), pelo ambiente de desenvolvimento
- [Cdrv8833](https://github.com/shurillu/Cdrv8833) e [L298N](https://github.com/AndreaLombardo/L298N), pelas bibliotecas dos drivers
- [Shields.io](https://shields.io/), [capsule-render](https://github.com/kyechan99/capsule-render) e [readme-typing-svg](https://github.com/DenverCoder1/readme-typing-svg), pela decoração deste README

## Equipe

<p align="center">
  <img src="https://img.shields.io/badge/%E2%9A%94%EF%B8%8F_Chamas_de_Anor-D%C3%BAnedain-8B0000?style=for-the-badge" alt="Chamas de Anor - Dúnedain">
  <br>
  <img src="https://img.shields.io/badge/House_of-the_Rangers-2F4F2F?style=flat-square" alt="House of the Rangers">
  <img src="https://img.shields.io/badge/GEAR-UEA-1f6feb?style=flat-square" alt="GEAR UEA">
  <img src="https://img.shields.io/badge/TIMS-2026-B8860B?style=flat-square" alt="TIMS 2026">
</p>

<p align="center">
  <i>"YOU DONT PASS"</i> 🔥
</p>

**Chamas de Anor - Dúnedain**  
Projeto desenvolvido no contexto do GEAR/UEA para o Torneio Interno de Mini-Sumô 2026.

### Sobre o nome

- **Dúnedain**: os "Homens do Oeste", descendentes de Númenor. No Norte, os remanescentes de Arnor ficaram conhecidos como os *Rangers do Norte*, guardiões discretos das estradas.
- **Chamas de Anor**: *Anor* é o Sol na língua élfica sindarin. A equipe leva a chama dessa luz para a arena.

## Licença

Distribuído sob a licença **MIT**. Veja [`../LICENSE`](../LICENSE) para mais detalhes.

<div align="center">

*Que a chama de Anor ilumine a arena.*

![footer](https://capsule-render.vercel.app/api?type=wave&color=8B0000&height=120&section=footer)

</div>