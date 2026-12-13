# Esteira Seletora

Projeto de uma esteira com controle de velocidade por PID e acionamento de um servo quando o sensor HW-201 detecta um objeto. O firmware do ATmega controla motor, sensor, servo e interface local; um ESP8266 conecta o equipamento a um broker MQTT. O dashboard web apresenta a telemetria e envia ajustes do PID por meio de uma API Node-RED.

## Arquitetura

```text
Sensor de presença HW-201, AS5600, encoder e LCD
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

## Diagrama de ligação

![Diagrama de ligação da esteira seletora](./docs/diagrama-ligacao.svg)

O diagrama mostra as ligações dos sensores, interface, ponte H, servo e ESP8266. Use fontes externas apropriadas para motor e servo e mantenha todos os GNDs em comum. Proteja o RX de 3,3 V do ESP8266 do sinal TX de 5 V do ATmega com conversor de nível.

## Estrutura do repositório

- `atmega/src` e `atmega/include`: firmware bare-metal AVR para leitura dos sensores, controle PID, PWM, acionamento por presença, LCD, encoder e protocolo UART.
- `atmega/Makefile`, `atmega/diagram.json` e `atmega/wokwi.toml`: compilação e circuito de simulação do ATmega no Wokwi.
- `esp8266/esteira_esp8266`: firmware Arduino para conexão Wi-Fi/MQTT e comunicação serial com o ATmega.
- `esp8266/esteira_esp8266/config.example.h`: modelo de configuração de rede, broker, tópicos e pinos seriais.
- `cloud/dashboard/index.html`: interface web de telemetria e ajuste dos parâmetros PID.

## Requisitos

- Um microcontrolador AVR compatível com os periféricos usados pelo firmware e clock de 16 MHz (valor padrão em `atmega/include/config.h`).
- Placa ESP8266 (por exemplo, NodeMCU ESP-12E) com suporte ao Arduino framework.
- Arduino IDE ou PlatformIO com o core ESP8266 para compilar e gravar o firmware.
- Bibliotecas Arduino `PubSubClient` e `ArduinoJson` (API 6, usada pelo código).
- Broker MQTT e Node-RED configurados para encaminhar os tópicos e disponibilizar os endpoints descritos abaixo.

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

- `GET /api/telemetria`: retorna um objeto JSON com `presenca` (0 ou 1), `rpm`, `setpoint`, `erro`, `p`, `i`, `d`, `kp`, `ki`, `kd` e `pecas`.
- `POST /api/ajuste`: recebe um objeto JSON com `kp`, `ki`, `kd` e `setpoint` e encaminha os valores ao tópico MQTT de ajuste.

Os tópicos MQTT, endereço e credenciais do broker são definidos em `config.h`. O dashboard usa `http://localhost:1880` como URL inicial do Node-RED; a URL pode ser alterada na própria página e fica salva no navegador.

Para abrir a interface, sirva `cloud/dashboard/index.html` por um servidor web ou abra o arquivo no navegador. Configure a URL do Node-RED na página para corresponder ao serviço em uso.

## Funcionamento

- O ATmega lê o AS5600 pela saída analógica no A1, calcula RPM no eixo monitorado (com compensação da redução configurada) e executa o PID do motor.
- O HW-201 no D2 sinaliza a presença; após o atraso configurado, o servo empurra o objeto e o firmware incrementa o contador de peças detectadas. O sensor fornece presença digital, não classificação de cor.
- O ESP8266 traduz a telemetria serial para JSON e publica via MQTT. Ajustes recebidos por MQTT são enviados ao ATmega pela serial.
- O dashboard consulta a telemetria a cada 500 ms e envia os parâmetros PID e o setpoint de velocidade para o Node-RED.

Valores de pinos, temporizações e parâmetros iniciais estão nos arquivos de configuração e módulos do firmware.

### Sensores e atuadores

- Conecte a saída analógica do AS5600 ao A1. O código assume a faixa analógica entre 10% e 90% de AVcc, configurada pelos limites ADC 102 e 921 em `atmega/include/config.h`; ajuste-os se o seu módulo apresentar outra faixa. O zero angular pode estar deslocado: observar 180°–360° no início não significa que a faixa elétrica do sensor corresponda a apenas meia volta. Como o eixo completa uma volta, mantenha a escala de volta completa; o cálculo usa diferenças angulares e trata a passagem de 360° para 0°.
- `CONFIG_AS5600_REDUCAO` deve ser 1 quando o AS5600 mede o eixo de saída da caixa. Se medir o eixo do motor antes da caixa, configure a razão de redução da caixa (por exemplo, 30 para uma caixa 30:1).
- O AS5600 é amostrado a cada 5 ms e o PID usa a velocidade média calculada no período de 50 ms. Cada incremento usa a menor variação angular; mantenha o eixo monitorado abaixo de 6000 RPM para não ultrapassar meia volta entre amostras.
- O setpoint inicia em 0 RPM para manter o motor parado. Ajuste a velocidade desejada pelo dashboard; o Node-RED deve encaminhar também o campo `setpoint` no JSON do tópico `esteira/ajuste`, junto com `kp`, `ki` e `kd`.
- No HW-201, conecte VCC e GND à alimentação compatível com o módulo e a saída digital `DO`/`OUT` ao D2 do ATmega. O firmware considera `DO` ativo em nível baixo e detecta a borda de descida. Ajuste o potenciômetro do módulo para regular a sensibilidade e confirme que a saída fica baixa quando um objeto é detectado. O HW-201 detecta reflexão/infravermelho e não substitui um sensor de cor dedicado.
- Alimente o motor e o servo por fontes apropriadas, não pelos pinos do ATmega, e conecte os GNDs em comum. Use um driver de motor compatível com a corrente do motor.
