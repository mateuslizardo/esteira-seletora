# Acesso ao servidor da esteira (Google Cloud)

Ambiente temporário do projeto acadêmico. Criado em 14/12/2026.

| Item | Valor |
|---|---|
| Projeto GCP | `esteira-517714` |
| Máquina virtual | `esteira` (`e2-small`, Debian 13, `us-central1-c`) |
| IP externo | `35.255.119.31` (pode mudar se a VM for parada) |
| Broker MQTT | `35.255.119.31:1883`, sem TLS |
| Usuário MQTT | `esteira` |
| Senha MQTT | `esteira` |
| Editor Node-RED | http://35.255.119.31:1880 |
| Usuário do editor | `esteira` |
| Senha do editor | `esteira` |
| Painel (sem senha) | http://35.255.119.31:1880/dashboard |

## `config.h` do ESP

Arquivo: `esp8266/esteira_esp8266/config.h` (ignorado pelo Git). Falta preencher só o Wi-Fi,
que deve ser de 2,4 GHz, com nome e senha comuns (eduroam não funciona).

```c
#define MQTT_HOST "35.255.119.31"
#define MQTT_PORT 1883
#define MQTT_USUARIO "esteira"
#define MQTT_SENHA "esteira"
```

## Entrar na máquina virtual (Cloud Shell)

```bash
gcloud compute ssh esteira --project=esteira-517714 --zone=us-central1-c
```

## Node-RED na máquina virtual

```bash
sudo systemctl status nodered      # ver se está rodando
sudo systemctl restart nodered     # reiniciar
sudo journalctl -u nodered -n 50   # ver os registros
```

Os fluxos estão em `node-red/flows.json`. No nó "Mosquitto local", o servidor é `localhost`,
com o usuário e a senha MQTT acima. Desativar a aba "Simulador ESP" ao ligar a placa real.

## Testar o broker

```bash
mosquitto_sub -h 35.255.119.31 -u esteira -P esteira -t 'esteira/#' -v
mosquitto_pub -h 35.255.119.31 -u esteira -P esteira -t esteira/telemetria -m '{"rpm":10}'
```

## Depois da avaliação

Apagar o projeto inteiro para encerrar a cobrança:

```bash
gcloud projects delete esteira-517714
```
