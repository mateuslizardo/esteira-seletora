# Relatório técnico — Esteira seletora

## 1. Objetivo do projeto

O projeto tem como objetivo desenvolver uma esteira transportadora com controle de velocidade em malha fechada e acionamento automático de um mecanismo de seleção. Um ATmega lê a velocidade do eixo por meio do sensor magnético AS5600, compara a medição ao setpoint e controla o motor com um controlador PID. Um sensor infravermelho HW-201 detecta a passagem de objetos; após um atraso configurado, o ATmega aciona um servo para empurrar o objeto e atualiza o contador de peças.

Um encoder rotativo e um LCD permitem interação local para visualizar e ajustar parâmetros do PID e o setpoint. A comunicação com um ESP8266 permite publicar telemetria e receber ajustes remotamente via MQTT. O sistema detecta presença, mas não identifica cor nem classifica objetos por tipo.

## 2. Diagrama de ligações

![Esquema de ligações da esteira seletora](./diagrama-circuito.svg)

O esquema representa as ligações dos módulos ao ATmega e destaca os sinais de controle, as alimentações e o terra comum. O LCD 1602 usa um adaptador I²C PCF8574, conectado a SDA/A4 e SCL/A5; o firmware não controla diretamente um LCD paralelo de 16 pinos sem esse adaptador ou uma alteração do driver.

O motor é alimentado por uma fonte compatível conectada à ponte H L298N, e o servo por uma fonte regulada externa dimensionada para sua corrente de pico. A lógica e os sensores são alimentados por uma fonte de 5 V adequada aos módulos. Os GNDs das fontes, ATmega, L298N, servo e ESP8266 devem ser comuns. O sinal TX de 5 V do ATmega deve ser reduzido para 3,3 V antes de chegar ao RX do ESP8266.

## 3. Lógica de controle

### Inicialização e temporização

Na inicialização, o ATmega configura temporizador, PWM, ADC, leitura de velocidade, UART, sensor de presença, LCD e encoder, inicializa o PID e habilita interrupções. O setpoint inicial é zero, mantendo o motor parado. O temporizador de 1 ms agenda as tarefas periódicas: leitura do AS5600 a cada 5 ms, atualização do PID e cálculo de RPM a cada 50 ms, envio de telemetria a cada 200 ms e atualização de um quadro do LCD a cada 60 ms.

### Medição de velocidade e controle do motor

O AS5600 é lido pela entrada analógica A1. A leitura ADC é convertida em posição angular de uma volta, com limites configuráveis no firmware. A cada amostra, o programa calcula a menor diferença angular, inclusive ao cruzar o limite de 360°/0°, e acumula o deslocamento. A velocidade é estimada em RPM no intervalo de controle de 50 ms, considerando a redução mecânica configurada.

O erro do controle é `setpoint - RPM medida`. A cada período, o PID calcula as parcelas proporcional, integral e derivativa; a derivada é baseada na variação da medição. A saída é limitada à faixa de 0 a 255 e aplicada como PWM ao pino D11, enquanto D4 e D5 definem a direção na ponte H. O firmware limita a parcela integral para evitar windup. Se o setpoint for zero ou negativo, a saída é zerada imediatamente.

### Detecção e acionamento do seletor

O HW-201 está ligado à entrada D2 e o firmware considera a saída ativa em nível baixo. A detecção é feita por interrupção na borda de descida. Quando um objeto é detectado no estado de espera, o contador é incrementado e o LED indicador acende. Após 100 ms, o servo é comandado para a posição de empurrar (23°); depois de 500 ms, retorna à posição de repouso (90°) e o sistema fica pronto para outra detecção.

### Interface e comunicação

O encoder permite selecionar e editar Kp, Ki e Kd, ou abrir a tela de setpoint e RPM real. O LCD apresenta os parâmetros, o erro, o setpoint e a velocidade medida. O firmware verifica periodicamente a disponibilidade do LCD e tenta reinicializar a comunicação I²C após uma falha.

O ATmega envia telemetria pela UART a 9600 baud ao ESP8266, que publica os dados via MQTT. Ajustes recebidos pelo ESP8266 são encaminhados ao ATmega pela serial. O Node-RED conecta os tópicos MQTT à API HTTP consumida pelo dashboard, que exibe a telemetria e envia os parâmetros PID e o setpoint.

## 4. Conclusão

A arquitetura do projeto integra controle de velocidade por PID, detecção de presença e acionamento temporizado de um servo em uma plataforma baseada no ATmega. A interface local com encoder e LCD permite ajustar e acompanhar o controle, enquanto o ESP8266, MQTT e Node-RED possibilitam monitoramento e envio remoto de parâmetros. O sensor instalado realiza detecção de presença; a classificação por cor ou tipo de objeto não faz parte das funções implementadas. O diagrama e a descrição documentam as ligações e a lógica prevista no firmware, devendo as conexões físicas respeitar as tensões, correntes e recomendações de alimentação de cada módulo.
