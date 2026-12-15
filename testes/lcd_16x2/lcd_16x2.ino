/*
 * Teste exclusivo do LCD 16x2 com plaquinha I2C (PCF8574), no Arduino Uno.
 *
 * Ligacao: GND->GND, VCC->5V, SDA->A4, SCL->A5. Solte o D0 para gravar.
 * Nao precisa de biblioteca extra. Resultado no Monitor Serial, a 9600.
 *
 * O teste escreve na memoria do LCD e le de volta. Se a leitura confere, a
 * ligacao entre a plaquinha e a tela esta boa, e so o contraste pode esconder
 * o texto.
 *
 * Repete sem parar: da para mexer nos contatos e no potenciometro e ver na hora.
 */
/*
 * I2C por software, sem a Wire: a versao que vem com a IDE 1.8.19 trava para
 * sempre se o barramento falhar, e aqui a falha e justamente o que se procura.
 */
const uint8_t SDA_PINO = A4, SCL_PINO = A5;

/* Ligacao usual da plaquinha: P0=RS P1=RW P2=E P3=luz P4..P7=D4..D7 */
const uint8_t RS = 0x01, RW = 0x02, EN = 0x04, LUZ = 0x08;

uint8_t endereco = 0;

/* Dreno aberto: solta a linha (pull-up leva a 5 V) ou puxa para o GND. */
void linha(uint8_t pino, bool nivel) {
  if (nivel) pinMode(pino, INPUT_PULLUP);
  else { digitalWrite(pino, LOW); pinMode(pino, OUTPUT); }
  delayMicroseconds(5);
}

void i2cParar() {
  linha(SDA_PINO, 0); linha(SCL_PINO, 1); linha(SDA_PINO, 1);
}

void i2cIniciar() {
  linha(SDA_PINO, 1); linha(SCL_PINO, 1);
  linha(SDA_PINO, 0); linha(SCL_PINO, 0);
}

/* Se a plaquinha ficou presa no meio de um byte, 9 pulsos a liberam. */
void i2cLiberar() {
  linha(SDA_PINO, 1);
  for (uint8_t i = 0; i < 9; i++) { linha(SCL_PINO, 0); linha(SCL_PINO, 1); }
  linha(SCL_PINO, 0);
  i2cParar();
}

bool i2cEscrever(uint8_t b) {
  for (uint8_t i = 0; i < 8; i++, b <<= 1) {
    linha(SDA_PINO, b & 0x80); linha(SCL_PINO, 1); linha(SCL_PINO, 0);
  }
  linha(SDA_PINO, 1); linha(SCL_PINO, 1);
  bool ack = digitalRead(SDA_PINO) == LOW;
  linha(SCL_PINO, 0);
  return ack;
}

bool enviar(uint8_t v) {
  i2cIniciar();
  bool ok = i2cEscrever(endereco << 1) && i2cEscrever(v);
  i2cParar();
  return ok;
}

uint8_t lerPorta() {
  uint8_t v = 0;
  i2cIniciar();
  if (i2cEscrever((endereco << 1) | 1)) {
    for (uint8_t i = 0; i < 8; i++) {
      linha(SCL_PINO, 1);
      v = (v << 1) | (digitalRead(SDA_PINO) == HIGH);
      linha(SCL_PINO, 0);
    }
    linha(SDA_PINO, 1); linha(SCL_PINO, 1); linha(SCL_PINO, 0); /* NACK */
  }
  i2cParar();
  return v;
}

void escreverNibble(uint8_t nibble, uint8_t rs) {
  uint8_t v = (nibble << 4) | rs | LUZ;
  enviar(v);
  enviar(v | EN);
  enviar(v);
  delayMicroseconds(50);
}

void escreverByte(uint8_t b, uint8_t rs) {
  escreverNibble(b >> 4, rs);
  escreverNibble(b & 0x0F, rs);
}

void comando(uint8_t c) {
  escreverByte(c, 0);
  if (c <= 0x03) delay(2);
}

uint8_t lerNibble() {
  uint8_t base = 0xF0 | RS | RW | LUZ; /* dados em 1: quem manda e o LCD */
  enviar(base);
  enviar(base | EN);
  uint8_t v = lerPorta() >> 4;
  enviar(base);
  return v;
}

uint8_t lerByte() {
  uint8_t alto = lerNibble();
  return (alto << 4) | lerNibble();
}

void iniciarLcd() {
  delay(50);
  escreverNibble(0x03, 0); delay(5);
  escreverNibble(0x03, 0); delay(1);
  escreverNibble(0x03, 0); delay(1);
  escreverNibble(0x02, 0); delay(1);
  comando(0x28); /* 4 bits, 2 linhas */
  comando(0x0C); /* tela ligada, sem cursor */
  comando(0x06);
  comando(0x01);
}

void texto(uint8_t linha, const char *t) {
  comando(0x80 | (linha ? 0x40 : 0x00));
  while (*t) escreverByte(*t++, RS);
}

bool procurar() {
  for (endereco = 0x20; endereco <= 0x3F; endereco++) {
    if (endereco == 0x28) endereco = 0x38;
    i2cIniciar();
    bool achou = i2cEscrever(endereco << 1);
    i2cParar();
    if (achou) return true;
  }
  return false;
}

/* Liga um pino da plaquinha por vez; devolve os que nao obedecem. */
uint8_t testarPinos() {
  uint8_t ruins = 0;
  for (uint8_t i = 0; i < 8; i++) {
    if (i == 3) continue; /* o P3 aciona o transistor da luz */
    uint8_t v = 1 << i;
    enviar(v);
    ruins |= (lerPorta() ^ v) & ~LUZ;
  }
  enviar(LUZ);
  return ruins;
}

void mostrarPinos(uint8_t bits) {
  const char *const nomes[8] = {"RS", "RW", "E", "luz", "D4", "D5", "D6", "D7"};
  for (uint8_t i = 0; i < 8; i++) {
    if (bits & (1 << i)) { Serial.print(' '); Serial.print(nomes[i]); }
  }
  Serial.println();
}

void setup() {
  /* Mantem a ponte H desligada durante o teste: IN1, IN2 e ENA em 0. */
  const uint8_t motor[] = {4, 5, 11};
  for (uint8_t i = 0; i < 3; i++) { digitalWrite(motor[i], LOW); pinMode(motor[i], OUTPUT); }

  Serial.begin(9600);
}

void loop() {
  Serial.println(F("\n=== Teste do LCD 16x2 ==="));

  linha(SDA_PINO, 1);
  linha(SCL_PINO, 1);
  bool presa = digitalRead(SDA_PINO) == LOW;
  i2cLiberar();
  if (digitalRead(SDA_PINO) == LOW || digitalRead(SCL_PINO) == LOW) {
    Serial.println(F("1. Plaquinha: SDA ou SCL EM CURTO com o GND."));
    delay(1500);
    return;
  }
  if (presa) Serial.println(F("   (o barramento estava preso; foi liberado)"));
  if (!procurar()) {
    Serial.println(F("1. Plaquinha: NAO RESPONDE. Confira 5V, GND, SDA (A4) e SCL (A5)."));
    delay(1500);
    return;
  }
  Serial.print(F("1. Plaquinha: OK em 0x"));
  Serial.println(endereco, HEX);

  Serial.println(F("2. Luz: deve piscar 3 vezes agora"));
  for (uint8_t i = 0; i < 3; i++) { enviar(0); delay(250); enviar(LUZ); delay(250); }

  uint8_t ruins = testarPinos();
  Serial.print(F("3. Pinos da plaquinha: "));
  if (ruins) { Serial.print(F("EM CURTO ou presos:")); mostrarPinos(ruins); }
  else Serial.println(F("OK, sem curto"));

  iniciarLcd();
  const uint8_t padrao[] = {0x55, 0xAA, 0x0F, 0xF0, 0x33, 0xCC};
  uint8_t lido[sizeof(padrao)];
  comando(0x80);
  for (uint8_t i = 0; i < sizeof(padrao); i++) escreverByte(padrao[i], RS);
  comando(0x80);
  for (uint8_t i = 0; i < sizeof(padrao); i++) lido[i] = lerByte();

  uint8_t erros = 0;
  bool semResposta = true;
  Serial.print(F("4. Memoria do LCD: escrito/lido"));
  for (uint8_t i = 0; i < sizeof(padrao); i++) {
    uint8_t x = padrao[i] ^ lido[i];
    erros |= (x & 0xF0) | (x << 4);
    if (lido[i] != 0xFF) semResposta = false;
    Serial.print(' '); Serial.print(padrao[i], HEX);
    Serial.print('/'); Serial.print(lido[i], HEX);
  }
  Serial.println();

  Serial.print(F(">> "));
  if (!erros) {
    Serial.println(F("LCD OK. Se nao aparece texto, gire o potenciometro de contraste."));
  } else if (semResposta) {
    Serial.println(F("A TELA NAO RESPONDE: solda dos pinos VSS, VDD, RS, RW ou E."));
  } else {
    Serial.print(F("LEITURA ERRADA: confira a solda de RS, RW, E e principalmente:"));
    mostrarPinos(erros);
  }

  /* Tela cheia de blocos: a melhor imagem para acertar o contraste. */
  iniciarLcd();
  for (uint8_t l = 0; l < 2; l++) {
    comando(0x80 | (l ? 0x40 : 0x00));
    for (uint8_t c = 0; c < 16; c++) escreverByte(0xFF, RS);
  }
  delay(3000);

  comando(0x01);
  texto(0, "Esteira Seletora");
  texto(1, "LCD OK 012345678");
  delay(4000);
}
