# Monitoramento de Sala de Servidores — IoT com ESP32-S3 e AWS

Sistema IoT desenvolvido para o monitoramento contínuo de temperatura e umidade em uma **Sala de Servidores**. O firmware roda em um **ESP32-S3 (N16R8)**, realiza leituras locais com sensor **DHT22**, consulta condições climáticas externas via API HTTP (**wttr.in**), exibe alertas visuais em **Display LCD 20x4 I2C** e **LEDs**, permite silenciamento local por botão e publica telemetria em tempo real no **AWS IoT Core** (MQTT/mTLS) com persistência no **Amazon DynamoDB**.

> **Turma:** Técnico em Desenvolvimento de Sistemas — SENAI (Escola 134)
> **Orientadores:** Prof. Thiago Oliveira · Prof. Felipe Tadeu
> **Equipe:** Mike · Carlos · Denner · Artur · Luiz · Henrique
> 📄 **Levantamento de Requisitos e Arquitetura:** consulte [REQUISITOS.md](./REQUISITOS.md).

## Funcionalidades

* **Monitoramento Ambiental Interno:** Leitura contínua de temperatura ($^\circ\text{C}$) e umidade relativa ($\%$) com sensor **DHT22** e detecção de falha de leitura (`isnan`).

* **Comparação com Clima Externo (API REST):** Consulta HTTP GET na API **wttr.in** (São Caetano do Sul) para obter temperatura (`%t`) e umidade (`%h`) externas e comparar com a climatização da sala.

* **Sistema de Alerta Local (`HI-TP` / `OK`):**

  * Temperatura $< 28\,^\circ\text{C}$: status `OK`, LED Verde aceso (`GPIO 14`), LED Vermelho apagado (`GPIO 13`).

  * Temperatura $\ge 28\,^\circ\text{C}$: status `HI-TP` (High Temperature), LED Vermelho aceso, LED Verde apagado.

  * **Botão de Reconhecimento (`GPIO 15`):** Permite ao operador reconhecer o alerta e alternar a sinalização visual dos LEDs durante um evento de alta temperatura.

* **Interface Local (LCD 20x4 I2C):** Exibe status de conexão Wi-Fi, leituras internas da sala de servidores (`Temp / Umid / Status`) e leituras externas da API.

* **Conectividade e Nuvem AWS:** Publicação periódica (a cada $3\text{ s}$) de telemetria JSON via **MQTT com TLS mútuo (mTLS)** utilizando a biblioteca `ConectividadeESP32` com certificados armazenados no **LittleFS**, gravando os registros no **DynamoDB** via Regra do AWS IoT Core.

## Hardware e Pinagem (Pinout)

Placa utilizada: **`esp32-s3-devkitc1-n16r8`**

| Componente | Pino / Interface | GPIO (ESP32-S3) | Função no Projeto | 
| ----- | ----- | ----- | ----- | 
| **Sensor DHT22** | `DATA` | `GPIO 4` | Leitura de temperatura e umidade interna | 
| **LED Vermelho** | Ânodo (`+`) | `GPIO 13` | Alerta de alta temperatura ($\ge 28\,^\circ\text{C}$ / `HI-TP`) | 
| **LED Verde** | Ânodo (`+`) | `GPIO 14` | Operação normal ($< 28\,^\circ\text{C}$ / `OK`) | 
| **Botão (`btnDesliga`)** | Sinal | `GPIO 15` | Reconhecimento/silenciamento visual do alerta | 
| **Display LCD 20x4** | `I2C` (`0x27`) | `SDA` / `SCL` | Exibição de status Wi-Fi, sala e API externa | 

## Instalação e Configuração

### 1. PlatformIO (`platformio.ini`)

O projeto utiliza o core `pioarduino` para suporte ao **ESP32-S3 N16R8** e sistema de arquivos **LittleFS** para os certificados da AWS:

```
[env:esp32-s3-devkitc1-n16r8]
platform = https://github.com/pioarduino/platform-espressif32/releases/download/stable/platform-espressif32.zip
board = esp32-s3-devkitc1-n16r8
framework = arduino
board_build.filesystem = littlefs

lib_deps =
    professorthiago/ConectividadeESP32 @ ^4.0.0
    bblanchon/ArduinoJson @ ^7.4.3
    adafruit/DHT sensor library @ ^1.4.7
    adafruit/Adafruit Unified Sensor @ ^1.1.15
    marcoschwartz/LiquidCrystal_I2C @ ^1.1.4
    professorthiago/Botao @ ^1.2.0

```

### 2. Certificados AWS no LittleFS (⚠️ Segurança)

Por segurança, **chaves privadas e certificados não são versionados neste repositório** (bloqueados via `.gitignore`). Antes de gravar o firmware, coloque os arquivos baixados do **AWS IoT Core** na pasta `data/certs/`:

```
projeto-iot/
├── platformio.ini          ← board_build.filesystem = littlefs
├── data/
│   └── certs/
│       ├── AmazonRootCA1.pem
│       ├── device.crt
│       └── private.key     ← NUNCA enviar para o GitHub
├── src/
│   └── main.cpp
├── .gitignore
├── README.md
└── REQUISITOS.md

```

Envie a partição de certificados para a flash do ESP32-S3 e faça o upload do código:

```
pio run -t uploadfs
pio run -t upload

```

## Arquitetura e Fluxo de Dados

```
[Sensor DHT22] ──┐
[Botão GPIO 15] ─┼──> [ESP32-S3 N16R8] ──> [LCD 20x4 I2C + LEDs]
[API wttr.in] ───┘          │
                            │ MQTT / TLS (8883)
                            ▼
                    [AWS IoT Core]
                    Tópico: senai134/sala_servidores/telemetria
                            │
                            │ Regra IoT (SELECT * FROM 'senai134/+/telemetria')
                            ▼
                   [Amazon DynamoDB]
                   Chaves: dispositivo (Partition) | timestamp (Sort)

```

### Payload JSON de Telemetria

```
{
  "dispositivo": "esp32s3-sala-servidores",
  "timestamp": 1733690000,
  "temperatura_interna": 24.5,
  "umidade_interna": 52.0,
  "temperatura_externa": 29,
  "umidade_externa": 65,
  "status": "OK"
}

```

### API Externa (`wttr.in`)

O firmware consulta a endpoint pública sem necessidade de chave de API:

```
const char *enderecoApiClima = "https://wttr.in/Sao+Caetano+do+Sul?m&lang=pt&format=";

```

| Parâmetro | Retorno | Uso no Sistema | 
| ----- | ----- | ----- | 
| `%f` | Temperatura atual em  graus celsius | Exibida na linha 2 do LCD e enviada na telemetria | 
| `%f` | Umidade relativa do ar em porcentagem | Exibida na linha 2 do LCD e enviada na telemetria | 

## Evidências de Funcionamento

> *(Adicionar os prints capturados durante a validação do sistema)*

* **Montagem Física e Display LCD 20x4:**
  `![Montagem Hardware](docs/hardware_lcd.png)`

* **AWS IoT Core (MQTT Test Client):**
  `![AWS IoT Core](docs/aws_iot_core.png)`

* **Registros no Amazon DynamoDB:**
  `![DynamoDB](docs/dynamodb.png)`

## Equipe

| Integrante | Responsabilidade | 
| ----- | ----- | 
| **Mike** | Documentação | 
| **Carlos** | Documentação, hardware, Thinkercad e AWS | 
| **Denner** | Documentação, Trello, site e apresentação | 
| **Arthur** | Programação e hardware  | 
| **Luiz** | Documentação | 
| **Henrique** | Documentação e maquete |
