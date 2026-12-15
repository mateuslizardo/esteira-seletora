# Relatório técnico — Esteira seletora

> **Versão de trabalho:** este documento descreve a arquitetura e o firmware do repositório. Os testes abaixo são propostas; ainda precisam ser executados e ter seus resultados registrados antes de serem apresentados como validação do protótipo.

## 1. Objetivo do projeto

O projeto tem como objetivo desenvolver uma esteira transportadora com controle de velocidade em malha fechada e acionamento automático de um mecanismo de seleção. Um ATmega lê a velocidade do eixo por meio do sensor magnético AS5600, compara a medição ao setpoint e controla o motor com um controlador PID. Um sensor infravermelho HW-201 detecta a passagem de objetos; após um atraso configurado, o ATmega aciona um servo para empurrar o objeto e atualiza o contador de peças.

Um encoder rotativo e um LCD permitem interação local para visualizar e ajustar parâmetros do PID e o setpoint. A comunicação com um ESP8266 permite publicar telemetria e receber ajustes remotamente via MQTT. O sistema detecta presença, mas não identifica cor nem classifica objetos por tipo.

## 2. Diagrama do sistema

### Arquitetura funcional

```mermaid
flowchart LR
    AS[AS5600<br/>velocidade do eixo] -->|sinal analógico A1| AVR[ATmega<br/>amostragem, PID e lógica de seleção]
    HW[HW-201<br/>detecção de presença] -->|sinal digital D2| AVR
    ENC[Encoder rotativo] <-->|D6, D7, D8| AVR
    LCD[LCD 1602 + adaptador I²C] <-->|SDA A4 / SCL A5| AVR
    AVR -->|PWM D11 + direção D4/D5| H[L298N / ponte H]
    H --> MOTOR[Motor DC da esteira]
    AVR -->|PWM D9| SERVO[Servo seletor]
    AVR <-->|UART 9600 baud| ESP[ESP8266]
    ESP <-->|Wi-Fi / MQTT| BROKER[Broker MQTT]
    BROKER <--> NR[Node-RED]
    NR <-->|HTTP| DASH[Dashboard web]
```

O diagrama de ligações físicas detalhado está em [`diagrama-ligacao.svg`](./diagrama-ligacao.svg). Ele mostra a pinagem do ATmega, sensores, LCD, encoder, ponte H, servo e ESP8266, além das recomendações de alimentação. Motor e servo devem usar fontes dimensionadas para suas correntes, não a saída de 5 V do ATmega; os GNDs devem ser comuns. O sinal de 5 V do TX do ATmega para o RX de 3,3 V do ESP8266 precisa de adaptação de nível.

### Ligações principais

| Módulo | Ligação ao ATmega / sistema |
|---|---|
| AS5600 | Saída analógica em A1; alimentação e GND conforme o módulo |
| HW-201 | Saída digital DO em D2; ativo em nível baixo no firmware |
| Encoder KY-040 | CLK em D6, DT em D7, SW em D8 |
| LCD 1602 com adaptador I²C | SDA em A4, SCL em A5; endereços usuais 0x27 e 0x3F |
| L298N | ENA/PWM em D11, IN1 em D4, IN2 em D5; motor ligado às saídas do driver |
| Servo | Sinal em D9; alimentação externa regulada e GND comum |
| ESP8266 NodeMCU | UART a 9600 baud: ATmega TX D1 para ESP RX via conversor de nível; ESP TX para ATmega RX D0; GND comum |

## 3. Lógica de controle

### Inicialização e temporização

Na inicialização, o ATmega configura temporizador, PWM, ADC, leitura de velocidade, UART, sensor de presença, LCD e encoder, inicializa o PID e habilita interrupções. O setpoint inicial é zero, mantendo o motor parado. O temporizador de 1 ms agenda as tarefas periódicas:

- Leitura do AS5600: a cada 5 ms.
- Atualização do PID e cálculo de RPM: a cada 50 ms.
- Envio de telemetria do ATmega: a cada 200 ms.
- Atualização local do LCD: um quadro a cada 60 ms; o conteúdo completo é percorrido em quatro quadros.

### Medição de velocidade e controle do motor

O AS5600 é lido pela entrada analógica A1. A leitura ADC é convertida em posição angular de uma volta, com limites configuráveis no firmware. A cada amostra, o programa calcula a menor diferença angular, inclusive ao cruzar o limite de 360°/0°, e acumula o deslocamento. A velocidade é estimada em RPM no intervalo de controle de 50 ms, considerando a redução mecânica configurada.

O erro do controle é `setpoint - RPM medida`. A cada período, o PID calcula as parcelas proporcional, integral e derivativa; a derivada é baseada na variação da medição. A saída é limitada à faixa de 0 a 255 e aplicada como PWM ao pino D11, enquanto D4 e D5 definem a direção na ponte H. O firmware inclui limitação da integral para evitar windup. Se o setpoint for zero ou negativo, a saída é zerada imediatamente.

### Detecção e acionamento do seletor

O HW-201 está ligado à entrada D2 e o firmware considera a saída ativa em nível baixo. A detecção é feita por interrupção na borda de descida. Quando um objeto é detectado no estado de espera, o contador é incrementado e o LED indicador acende. Após 100 ms, o servo é comandado para a posição de empurrar (23°); depois de 500 ms, retorna à posição de repouso (90°) e o sistema fica pronto para outra detecção. Esses tempos e ângulos são definidos em `atmega/include/config.h`.

### Interface local e comunicação remota

O encoder permite selecionar e editar Kp, Ki e Kd, ou abrir a tela de setpoint/RPM real. O LCD mostra os parâmetros, o erro e, na tela alternativa, o setpoint e a velocidade medida. O LCD I²C é verificado periodicamente; após falha, o firmware tenta reencontrá-lo e reinicializá-lo. O driver TWI também tenta liberar o barramento com até nove pulsos de SCL e uma condição de STOP.

O ATmega envia telemetria pela UART ao ESP8266, que publica dados via MQTT. Ajustes recebidos pelo ESP8266 são enviados ao ATmega pela serial. O Node-RED conecta os tópicos MQTT à API HTTP usada pelo dashboard para exibir telemetria e enviar parâmetros PID e setpoint.

## Testes sugeridos para completar o relatório

> Para cada teste, anotem configuração e instrumentos, procedimento, valores esperados, valores medidos, resultado (aprovado/reprovado) e observações. Não preencham resultados antes de executar o teste.

1. **Inicialização e alimentação:** conferir tensão nos trilhos de 5 V e na alimentação do motor/servo durante repouso e operação; observar reinicializações, aquecimento e queda de tensão.
2. **Sentido e controle do motor:** começar com setpoint zero; aplicar alguns setpoints baixos e seguros e confirmar partida, sentido correto, resposta do PWM e parada ao retornar o setpoint a zero.
3. **Precisão e estabilidade de RPM:** comparar a leitura do firmware com um tacômetro em vários setpoints. Registrar erro absoluto/percentual, tempo de subida, oscilação e tempo de estabilização.
4. **Resposta a perturbação:** com velocidade estável, aplicar uma carga mecânica segura e observar recuperação da RPM e comportamento do PID; repetir com diferentes Kp, Ki e Kd dentro de limites seguros.
5. **Sensor de presença e seletor:** passar objetos individualmente em velocidades diferentes; confirmar detecção, incremento único do contador, atraso de acionamento, curso do servo e retorno ao repouso. Repetir sem objeto para verificar falsos acionamentos.
6. **Encoder e LCD:** navegar pelas telas, alterar cada parâmetro e setpoint, observar limites e confirmar que os valores e marcadores são legíveis e atualizados.
7. **Recuperação do LCD/I²C:** com o sistema ligado, desconectar e reconectar apenas a alimentação do LCD/adaptador. Confirmar que a tela volta a exibir dados sem reset do ATmega; registrar tempo de recuperação e se é necessário reconectar também SDA/SCL.
8. **Comunicação serial e telemetria:** verificar UART a 9600 baud, consistência dos campos enviados e intervalo de atualização; desconectar/reconectar o ESP8266 e verificar recuperação sem interromper o controle local.
9. **Integração MQTT/Node-RED/dashboard:** conferir publicação de telemetria e envio de setpoint/Kp/Ki/Kd do dashboard até o ATmega, confirmando os valores nos dois sentidos.
10. **Teste prolongado:** operar por um período definido com carga representativa. Registrar reinicializações, perdas de comunicação, contagem de objetos, variações de velocidade e aquecimento dos componentes.

Ao inserir os resultados, acrescentem a data, a versão/commit do firmware, os componentes utilizados e as condições de ensaio. Falhas e limitações devem ser descritas junto com as ações corretivas; não substituam resultados observados por valores esperados.
