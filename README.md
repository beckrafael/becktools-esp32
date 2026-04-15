# BeckTools ESP32

Projeto base para automação residencial com ESP32. Fornece infraestrutura de Wi-Fi com provisionamento via portal captivo, servidor web, OTA, mDNS, controle de persiana por motor de passo (Roller Blind) e integração com o SinricPro (Alexa/Google Home).

**Hardware testado:** ESP32 DOIT DevKit V1

---

## Sumário

1. [Pré-requisitos](#pré-requisitos)
2. [Configurando o ambiente — VS Code + PlatformIO](#configurando-o-ambiente--vs-code--platformio)
3. [Primeiro deploy (USB serial)](#primeiro-deploy-usb-serial)
4. [Getting started — Configuração de rede Wi-Fi](#getting-started--configuração-de-rede-wi-fi)
5. [OTA — Deploy sem cabo](#ota--deploy-sem-cabo)
6. [Roller Blind — Motor de passo com A4988 + NEMA 17](#roller-blind--motor-de-passo-com-a4988--nema-17)
7. [SinricPro — Integração com Alexa / Google Home](#sinricpro--integração-com-alexa--google-home)
8. [Troubleshooting](#troubleshooting)

---

## Pré-requisitos

- [VS Code](https://code.visualstudio.com/)
- Extensão [PlatformIO IDE](https://marketplace.visualstudio.com/items?itemName=platformio.platformio-ide) — instalada automaticamente ao abrir o projeto (ver abaixo)
- Cabo USB para o ESP32 (primeiro deploy)
- ESP32 DOIT DevKit V1 (ou compatível)

---

## Configurando o ambiente — VS Code + PlatformIO

1. Instale o [VS Code](https://code.visualstudio.com/).
2. Clone ou abra esta pasta no VS Code (`File › Open Folder…`).
3. O VS Code detecta o arquivo `.vscode/extensions.json` e exibe automaticamente a notificação **"Do you want to install the recommended extensions?"** — clique em **Install** para instalar o PlatformIO IDE.
4. O PlatformIO detecta automaticamente o `platformio.ini` e instala as dependências na primeira abertura.
5. Aguarde o índice de bibliotecas carregar (barra de status inferior).

---

## Primeiro deploy (USB serial)

1. Conecte o ESP32 via USB.
2. Na barra lateral do PlatformIO, selecione o ambiente **`becktools-esp32`**.
3. Clique em **Upload** (→) para compilar e gravar via serial.
4. Abra o **Monitor Serial** (ícone de plug) a `115200 baud` para acompanhar os logs.

---

## Getting started — Configuração de rede Wi-Fi

Na primeira inicialização (sem credenciais salvas) o ESP32 sobe no modo **Access Point**:

| Item | Valor |
|------|-------|
| SSID | `BeckTools_ESP32` |
| Endereço | `192.168.1.1` |

1. No celular ou computador, conecte-se à rede Wi-Fi **`BeckTools_ESP32`**.
2. Abra o navegador e acesse **`http://192.168.1.1`**.
3. Na página inicial, localize o formulário de configuração de rede, informe o **SSID** e a **senha** da sua rede Wi-Fi e envie.
4. O ESP32 tentará conectar-se à rede informada mantendo o AP ativo temporariamente.
5. Quando a conexão for estabelecida, **a página exibe o novo IP e um link direto** para a interface já na rede conectada.
6. Clique no link e confirme que a página abre normalmente — isso indica que o provisionamento foi concluído com sucesso.
7. Após ~15 segundos o dispositivo reinicia fixado na rede configurada.

> **Dica:** anote o IP exibido ou configure reserva de IP no roteador. Após reiniciar, o ESP32 estará disponível em `becktools-esp32.local` (mDNS) na mesma rede.

---

## OTA — Deploy sem cabo

O OTA permite gravar novo firmware via Wi-Fi, sem conectar o cabo USB.

### Pré-requisitos para OTA

- ESP32 já gravado com o firmware base (feito via USB serial, conforme seção anterior).
- ESP32 conectado na mesma rede Wi-Fi do computador.
- mDNS funcionando (`becktools-esp32.local` acessível) **ou** IP conhecido.

### Realizando o deploy OTA

1. Faça o primeiro deploy via USB serial (ambiente `becktools-esp32`).
2. Confirme que o ESP32 está online: acesse `http://becktools-esp32.local` no navegador.
3. Faça as alterações desejadas no código.
4. No VS Code, troque para o ambiente **`becktools-esp32-ota`**:
   - Na barra inferior do PlatformIO clique no nome do ambiente atual e selecione `becktools-esp32-ota`.
5. Clique em **Upload**. O PlatformIO enviará o firmware via `espota` usando a senha `esp32ota`.
6. Acompanhe o progresso no Monitor Serial ou nos logs do PlatformIO.

> **Senha OTA:** definida em `src/ota_mdns.cpp` (`OTA_PASSWORD`, padrão `esp32ota`) e no `platformio.ini` (`--auth=esp32ota`). Altere nos dois lugares se quiser customizá-la.

---

## Roller Blind — Motor de passo com A4988 + NEMA 17

Esta implementação foi projetada para o cenário de uma **persiana de rolo**, mas a classe `RollerBlind` pode ser adaptada para qualquer mecanismo que utilize motor de passo — basta ajustar os pinos, velocidade, aceleração e número máximo de passos conforme o seu projeto.

### Ativando no código

Descomente as três linhas marcadas com `// Descomente a linha abaixo para ativar o Roller Blind` em `src/main.cpp`:

```cpp
// include — topo do arquivo
#include "roller_blind.h"

// setup()
rollerBlind.begin();

// loop()
rollerBlind.loop();
```

### Pinos (definidos em `include/main.h`)

| Define | Pino ESP32 | Conectar em |
|--------|-----------|-------------|
| `STEP_PIN` | GPIO 26 | STEP do A4988 |
| `DIR_PIN` | GPIO 25 | DIR do A4988 |
| `EN_PIN` | GPIO 27 | EN do A4988 |

### Ligação A4988 → NEMA 17

```
ESP32 GPIO 26  ──►  STEP   ┐
ESP32 GPIO 25  ──►  DIR    ├─ A4988
ESP32 GPIO 27  ──►  ENABLE ┘
3.3 V / GND    ──►  VDD / GND lógico do A4988
12 V / GND     ──►  VMOT / GND do A4988
A4988 1A/1B    ──►  Bobina A do NEMA 17
A4988 2A/2B    ──►  Bobina B do NEMA 17
```

> **Atenção:** ajuste o potenciômetro do A4988 para a corrente correta do seu motor antes de energizar. O driver desabilita o EN (HIGH) automaticamente quando o motor para, eliminando ruído de idle.

### Configuração de curso

Após ativar, configure os parâmetros no código conforme o seu mecanismo:

```cpp
rollerBlind.setSpeed(1000);          // passos/segundo
rollerBlind.setAcceleration(2000);   // passos/s²
rollerBlind.setMaxSteps(10000);      // define o fim de curso — no caso da persiana, 100% fechada
```

`setMaxSteps` é o ponto de referência máximo do motor: `0` representa a posição inicial (persiana aberta / ponto de origem) e o valor definido representa o fim do curso (persiana 100% fechada). Ajuste esse valor ao número real de passos que o seu mecanismo percorre entre os dois extremos.

### Página de teste do motor

Com o Roller Blind ativado e o ESP32 conectado na rede, acesse:

```
http://becktools-esp32.local/roller-blind
```

A página oferece controle completo do motor pelo navegador:

| Controle | Descrição |
|----------|-----------|
| **Slider "Ir para posição"** | Arraste para a porcentagem desejada (0 % = aberto, 100 % = fechado) e toque em **Ir para posição**. |
| **Abrir** | Move o motor até a posição 0 (zero definido). |
| **Fechar** | Move o motor até o limite máximo de passos definido. |
| **↑ Subir** | Move continuamente em direção a aberto enquanto o botão estiver pressionado. |
| **↓ Descer** | Move continuamente em direção a fechado enquanto o botão estiver pressionado. |
| **Parar** | Para o motor imediatamente com desaceleração suave. |
| **Definir Zero** | Marca a posição atual como 0 % (ponto de origem — persiana totalmente aberta). |
| **Definir Limite** | Marca a posição atual como 100 % (fim de curso — persiana totalmente fechada). Equivale a `setMaxSteps`. |
| **Inverter direção** | Inverte o sentido de rotação, útil quando o motor está montado ao contrário. |
| **Velocidade** | Define a velocidade em passos/segundo. Há atalhos para 1000, 2000 e 3000, além de campo livre. Mínimo: 100. Padrão: 800. |

> **Fluxo recomendado na primeira instalação:** mova manualmente o motor até a posição aberta e toque em **Definir Zero**; em seguida acione **Fechar** ou use **↓ Descer** até a posição fechada e toque em **Definir Limite**. A partir daí o percentual estará calibrado.

---

## SinricPro — Integração com Alexa / Google Home

### Pré-requisito

O **Roller Blind** deve estar ativado (o SinricPro controla a persiana).

### Criando o dispositivo no portal SinricPro

1. Acesse [sinric.pro](https://sinric.pro) e crie uma conta.
2. Crie um novo dispositivo do tipo **Blinds** (persianas).
3. Anote o **APP KEY**, **APP SECRET** e o **Device ID** gerados.

### Configurando as credenciais

Informe as credenciais via `build_flags` no `platformio.ini` (não commite segredos no código):

```ini
[env:becktools-esp32]
build_flags =
    -D APP_KEY='"sua-app-key"'
    -D APP_SECRET='"seu-app-secret"'
    -D BLINDS_ID='"seu-device-id"'
```

### Ativando no código

Descomente as três linhas marcadas com `// Descomente a linha abaixo para ativar o SinricPro` em `src/main.cpp`:

```cpp
// include — topo do arquivo
#include "sinric_pro.h"

// setup() — dentro do bloco "else" (Wi-Fi conectado)
setupSinricPro();

// loop()
loopSinricPro();
```

### Pareando com Alexa / Google Home

Após gravar o firmware com as credenciais configuradas, use o aplicativo **SinricPro** no celular para parear com Alexa ou Google Home e controlar a persiana por voz.

---

## Troubleshooting

### ESP32 não aparece na rede após provisionamento

- Verifique no monitor serial se a mensagem de conexão bem-sucedida foi exibida.
- Confirme que o dispositivo **trocou de rede**: o AP `BeckTools_ESP32` deve desaparecer ou ficar temporariamente visível durante a transição.
- Verifique SSID e senha — sem acentos ou caracteres especiais problemáticos.
- Acesse `http://becktools-esp32.local` ou use o IP exibido durante o provisionamento.
- Se necessário, apague as credenciais chamando `WiFiConfig::clearCredentials()` no código. Regravar o firmware **não** apaga as credenciais — elas ficam salvas no LittleFS, partição separada da flash.

### OTA falha com "Auth Failed"

- Confirme que a senha em `src/ota_mdns.cpp` (`OTA_PASSWORD`) e no `platformio.ini` (`--auth=`) são idênticas.

### OTA falha no meio ou ao final do upload

A **instabilidade de rede tem grande impacto no deploy via OTA**. O firmware é transferido por completo, mas o ESP32 precisa validar o pacote (verificação MD5) e reiniciar aplicando a nova imagem — qualquer interrupção nessa etapa causa falha.

Causas comuns e soluções:

- **Sinal Wi-Fi fraco** — aproxime o ESP32 do roteador durante o deploy OTA.
- **Interferências ou congestionamento no canal Wi-Fi** — evite uploads em horários de alto tráfego na rede.
- **DHCP / ARP instável** — reserve um IP fixo para o ESP32 no roteador e use o IP diretamente no `upload_port` em vez de `becktools-esp32.local`.
- **mDNS intermitente no Windows** — se `becktools-esp32.local` não resolver de forma confiável, substitua pelo IP fixo no `platformio.ini`:

  ```ini
  upload_port = 192.168.x.x   ; IP fixo do ESP32
  ```

- **Timeout do PlatformIO** — se o upload chega a 100% mas o ESP32 demora a reiniciar, adicione a flag de timeout estendido:

  ```ini
  upload_flags = --auth=esp32ota --timeout=60
  ```

> **Dica:** ao menor sinal de falha recorrente via OTA, volte ao upload por USB serial para garantir a gravação do firmware.

### Motor vibra mas não gira / aquece demais

- Verifique a ordem das bobinas (A1/A2 e B1/B2) — inverter um par inverte o sentido.
- Ajuste o Vref do A4988 para a corrente nominal do NEMA 17 utilizado.
- Verifique a tensão de alimentação do motor (VMOT), recomendado 12 V para NEMA 17.
