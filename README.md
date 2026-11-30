# Esteira Seletora

Projeto de uma esteira seletora com controle de velocidade por PID e separação de peças por leitura de luminosidade. O firmware do ATmega controla motor, sensores, servo e interface local; um ESP8266 conecta o equipamento a um broker MQTT. O dashboard web apresenta a telemetria e envia ajustes do PID por meio de uma API Node-RED.

## Arquitetura

```text
Sensor de presença, LDR, encoder e LCD
                  │
                  ▼
             ATmega (AVR)
                  │ UART
                  ▼
               ESP8266 ─── Wi-Fi ─── Broker MQTT
                                       │
                                Node-RED (externo)
                                       │ HTTP
                                       ▼
                              Dashboard no navegador
```

O Node-RED e o broker MQTT fazem parte da implantação e não estão incluídos neste repositório.

## Estrutura do repositório

- `atmega/src` e `atmega/include`: firmware AVR para leitura dos sensores, controle PID, PWM, triagem, LCD, encoder e protocolo UART.
- `esp8266/esteira_esp8266`: firmware Arduino para conexão Wi-Fi/MQTT e comunicação serial com o ATmega.
- `esp8266/esteira_esp8266/config.example.h`: modelo de configuração de rede, broker, tópicos e pinos seriais.
- `cloud/dashboard/index.html`: interface web de telemetria e ajuste dos parâmetros PID.

## Requisitos

- Um microcontrolador AVR compatível com os periféricos usados pelo firmware e clock de 16 MHz (valor padrão em `atmega/include/config.h`).
- Placa ESP8266 (por exemplo, NodeMCU ESP-12E) com suporte ao Arduino framework.
- Arduino IDE ou PlatformIO com o core ESP8266 para compilar e gravar o firmware.
- Bibliotecas Arduino `PubSubClient` e `ArduinoJson` (API 6, usada pelo código).
- Broker MQTT e Node-RED configurados para encaminhar os tópicos e disponibilizar os endpoints descritos abaixo.

O repositório não inclui projeto de build para o firmware AVR nem especifica o modelo exato do microcontrolador. Configure a ferramenta AVR (por exemplo, AVR-GCC) com o MCU correspondente à sua placa antes de compilar.

## Configuração e execução

### ESP8266

1. Copie `esp8266/esteira_esp8266/config.example.h` para `esp8266/esteira_esp8266/config.h`.
2. Preencha SSID e senha do Wi-Fi e os dados do broker MQTT. Se necessário, ajuste tópicos e pinos seriais.
3. Abra `esp8266/esteira_esp8266/esteira_esp8266.ino` na Arduino IDE, instale as bibliotecas listadas acima e selecione a placa ESP8266 correta.
4. Compile e grave o programa.

Não versionar credenciais reais; mantenha os dados de cada instalação apenas no `config.h` local.

### ATmega

Compile os arquivos em `atmega/src` junto com os cabeçalhos de `atmega/include`, usando a ferramenta e o modelo de MCU correspondentes à placa. A frequência padrão e os parâmetros iniciais do PID estão em `atmega/include/config.h`.

### Comunicação e integração

Configure a serial entre as placas em 9600 baud e compartilhe o GND. No NodeMCU ESP-12E, o exemplo usa GPIO14 (D5) como RX e GPIO12 (D6) como TX; conecte o TX do ESP8266 ao RX do ATmega e vice-versa. O ESP8266 usa lógica de 3,3 V: proteja seu pino RX do sinal de 5 V do ATmega com conversor de nível apropriado. Esses pinos e a velocidade podem ser alterados em `config.h`, mas devem corresponder nos dois firmwares.

O firmware do ESP8266 publica a telemetria em `esteira/telemetria` e recebe ajustes em `esteira/ajuste` por padrão. O Node-RED deve conectar esses tópicos à API HTTP consumida pelo dashboard:

- `GET /api/telemetria`: retorna um objeto JSON com `ldr`, `rpm`, `setpoint`, `erro`, `p`, `i`, `d`, `kp`, `ki`, `kd`, `brancas` e `pretas`.
- `POST /api/ajuste`: recebe um objeto JSON com `kp`, `ki` e `kd` e encaminha os valores ao tópico MQTT de ajuste.

Os tópicos MQTT, endereço e credenciais do broker são definidos em `config.h`. O dashboard usa `http://localhost:1880` como URL inicial do Node-RED; a URL pode ser alterada na própria página e fica salva no navegador.

Para abrir a interface, sirva `cloud/dashboard/index.html` por um servidor web ou abra o arquivo no navegador. Configure a URL do Node-RED na página para corresponder ao serviço em uso.

## Funcionamento

- O ATmega executa o controle PID do motor e envia telemetria pela UART.
- O sensor de presença inicia a leitura do LDR; a peça é classificada pelo limiar configurado e desviada pelo servo.
- O ESP8266 traduz a telemetria serial para JSON e publica via MQTT. Ajustes recebidos por MQTT são enviados ao ATmega pela serial.
- O dashboard consulta a telemetria a cada 500 ms e envia os parâmetros PID para o Node-RED.

Valores de pinos, limiar do LDR, temporizações e parâmetros iniciais estão nos arquivos de configuração e módulos do firmware.
