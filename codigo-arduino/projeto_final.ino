/*
 * ============================================================
 * PROJETO FINAL — Monitor de Luz LDR + NAVE LDR (Mini Game)
 * Arduino Mega WiFi + LCD Keypad Shield 16x2 + LDR + LED Vermelho
 *
 * CONEXÕES:
 *   LDR:        5V ---> [LDR] ---> A8 ---> [Resistor 10kΩ] ---> GND
 *   LED vermelho: D44 ---> [Perna longa +] [Perna curta -] ---> [Resistor 220Ω] ---> GND
 *               *** IMPORTANTE: Use D44 (suporta PWM para variar o brilho) ***
 *
 * MODOS DE OPERAÇÃO:
 *
 * MODO 1 — MONITOR (padrão ao ligar):
 *   Linha 0: valor bruto do LDZ + barrinha de luminosidade
 *   Linha 1: limiar configurável + intensidade do LED em %
 *   O LED VERMELHO acende e brilha proporcionalmente à luz que o LDR recebe.
 *   CIMA     → Aumenta o limiar +50
 *   BAIXO    → Diminui o limiar -50
 *   DIREITA  → Ajuste fino +5
 *   ESQUERDA → Ajuste fino -5
 *   SELECT (segurado 2s) → Entra no JOGO
 *
 * MODO 2 — NAVE LDR (Mini Game):
 *   A NAVE está na esquerda. Inimigos vêm da direita.
 *   O LDR CONTROLA O DISPARO: Cubra o LDR → nave não atira.
 *                             Aponte lanterna → nave atira sozinha!
 *   O LDR também controla a velocidade dos inimigos.
 *   CIMA/BAIXO → move a nave entre as linhas
 *   DIREITA    → dispara manualmente (mesmo com pouca luz)
 *   SELECT (segurado 2s) → Volta para o MONITOR
 *   LED pisca nas explosões e brilha com o LDR.
 * ============================================================
 */

#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

// --- PINOS ---
const int PINO_BOTOES = A0;
const int PINO_LDR    = A8;
const int PINO_LED    = 44; // PWM habilitado no Mega!

// --- ENUMS ---
enum Botao { NENHUM, DIREITA, CIMA, BAIXO, ESQUERDA, SELECT };
enum Modo  { MONITOR, JOGO, GAME_OVER_SCREEN };

Modo modoAtual = MONITOR;

// --- MEDIA MOVEL DO LDR ---
const int AMOSTRAS = 10;
int buf[AMOSTRAS];
int idxBuf = 0;
long somaLDR = 0;
int valorLDR = 0;

// --- MONITOR ---
int limiar = 512;

// --- TEMPORIZAÇÃO GERAL ---
unsigned long ultimaLeituraLDR  = 0;
unsigned long ultimoBotao       = 0;
unsigned long ultimoDisplay     = 0;
unsigned long selectSegurouEm   = 0;
bool selectEstaSegurado         = false;

const unsigned long INTERVALO_LDR  = 100;
const unsigned long DEBOUNCE_BTN   = 180;
const unsigned long HOLD_SELECT_MS = 2000;

// ============================================================
// CUSTOM CHARACTERS
// ============================================================
byte blocoChar[8]  = { B11111,B11111,B11111,B11111,B11111,B11111,B11111,B11111 };

byte naveChar[8]   = { B00100,B00110,B11111,B11111,B11111,B00110,B00100,B00000 };
byte balChar[8]    = { B00000,B00000,B00100,B01110,B00100,B00000,B00000,B00000 };
byte inimChar[8]   = { B10001,B01110,B11111,B10101,B11111,B00100,B01010,B00000 };
byte explChar[8]   = { B10101,B01010,B10101,B01110,B10101,B01010,B10101,B00000 };

// ============================================================
// GAME STATE
// ============================================================
int  naveRow    = 0;       // linha da nave (0 ou 1)
bool balAtivo   = false;
int  balRow     = 0;
int  balCol     = 0;

const int MAX_INIM = 3;
bool inimAtivo[MAX_INIM];
int  inimRow[MAX_INIM];
int  inimCol[MAX_INIM];

int  score      = 0;
int  vidas      = 3;
bool jogoAtivo  = false;

unsigned long ultimoMovInim    = 0;
unsigned long ultimoMovBal     = 0;
unsigned long ultimoSpawn      = 0;
unsigned long ultimoAutoFire   = 0;

// Frame buffer (para evitar flickering no jogo)
char curFrame[2][16];
char prevFrame[2][16];

// ============================================================
// LEITURA DOS BOTÕES
// ============================================================
Botao lerBotao() {
  int v = analogRead(PINO_BOTOES);
  if (v > 1000) return NENHUM;
  if (v < 50)   return DIREITA;
  if (v < 200)  return CIMA;
  if (v < 400)  return BAIXO;
  if (v < 600)  return ESQUERDA;
  if (v < 800)  return SELECT;
  return NENHUM;
}

// ============================================================
// RENDERIZAÇÃO DO JOGO (FRAME BUFFER — SEM FLICKERING)
// ============================================================
void limparFrame() {
  for (int r = 0; r < 2; r++)
    for (int c = 0; c < 16; c++)
      curFrame[r][c] = ' ';
}

void setChar(int row, int col, char ch) {
  if (col >= 0 && col < 16 && row >= 0 && row < 2)
    curFrame[row][col] = ch;
}

void renderizarFrame(bool forcarTudo = false) {
  for (int r = 0; r < 2; r++) {
    for (int c = 0; c < 16; c++) {
      if (curFrame[r][c] != prevFrame[r][c] || forcarTudo) {
        lcd.setCursor(c, r);
        byte ch = (byte)curFrame[r][c];
        lcd.write(ch); // funciona para ASCII e custom chars (bytes 0-7)
        prevFrame[r][c] = curFrame[r][c];
      }
    }
  }
}

void forcarLimpezaFrame() {
  for (int r = 0; r < 2; r++)
    for (int c = 0; c < 16; c++)
      prevFrame[r][c] = 0xFF; // força redesenho completo
}

// ============================================================
// CARREGAMENTO DE CHARS POR MODO
// ============================================================
void carregarCharsMonitor() {
  lcd.createChar(0, blocoChar);
}

void carregarCharsJogo() {
  lcd.createChar(0, naveChar);   // char '\x00' = nave
  lcd.createChar(1, balChar);    // char '\x01' = bala
  lcd.createChar(2, inimChar);   // char '\x02' = inimigo
  lcd.createChar(3, explChar);   // char '\x03' = explosão
}

// ============================================================
// MODO MONITOR
// ============================================================
void atualizarMonitor() {
  unsigned long agora = millis();
  if (agora - ultimoDisplay < 150) return;
  ultimoDisplay = agora;

  int pct = map(valorLDR, 0, 1023, 0, 100);
  pct = constrain(pct, 0, 100);

  // LED vermelho brilha proporcionalmente ao LDR
  int pwmLed = map(valorLDR, 0, 1023, 0, 255);
  analogWrite(PINO_LED, pwmLed);

  // Linha 0: valor + barrinha
  lcd.setCursor(0, 0);
  lcd.print("LDR:");
  if (valorLDR < 1000) lcd.print(" ");
  if (valorLDR < 100)  lcd.print(" ");
  if (valorLDR < 10)   lcd.print(" ");
  lcd.print(valorLDR);
  lcd.print(" ");
  int blocos = map(valorLDR, 0, 1023, 0, 6);
  for (int i = 0; i < 6; i++)
    i < blocos ? lcd.write(byte(0)) : lcd.print(" ");

  // Linha 1: limiar + intensidade LED
  lcd.setCursor(0, 1);
  lcd.print("Lim:");
  if (limiar < 1000) lcd.print(" ");
  if (limiar < 100)  lcd.print(" ");
  if (limiar < 10)   lcd.print(" ");
  lcd.print(limiar);
  lcd.print(" LED:");
  if (pct < 10)  lcd.print(" ");
  if (pct < 100) lcd.print(" ");
  lcd.print(pct);
  lcd.print("%");
}

// ============================================================
// MODO JOGO
// ============================================================
void dispararBala() {
  if (!balAtivo) {
    balAtivo = true;
    balRow   = naveRow;
    balCol   = 1; // sai do lado da nave (col 0)
    ultimoMovBal = millis();
  }
}

bool verificarColisao() {
  if (!balAtivo) return false;
  for (int i = 0; i < MAX_INIM; i++) {
    if (inimAtivo[i] && inimRow[i] == balRow && inimCol[i] == balCol) {
      // ACERTOU!
      inimAtivo[i] = false;
      balAtivo     = false;
      score++;
      // Explosão no lugar do inimigo
      lcd.setCursor(balCol, balRow);
      lcd.write(byte(3)); // char explosão
      analogWrite(PINO_LED, 255); // LED full na explosão
      delay(60);
      analogWrite(PINO_LED, map(valorLDR, 0, 1023, 0, 255));
      return true;
    }
  }
  return false;
}

void spawnarInimigo() {
  for (int i = 0; i < MAX_INIM; i++) {
    if (!inimAtivo[i]) {
      inimAtivo[i] = true;
      inimRow[i]   = random(0, 2);
      inimCol[i]   = 15;
      return;
    }
  }
}

void atualizarJogo() {
  unsigned long agora = millis();

  // Velocidade dos inimigos: mais luz = inimigos mais rápidos
  unsigned long velInim  = map(valorLDR, 0, 1023, 900, 250);
  // Velocidade de spawn: mais luz = mais inimigos
  unsigned long velSpawn = map(valorLDR, 0, 1023, 3500, 1200);
  // Auto-fire rate: mais luz = atira mais rápido
  unsigned long velFire  = map(valorLDR, 0, 1023, 0, 500);

  // LED brilha com LDR durante o jogo
  analogWrite(PINO_LED, map(valorLDR, 0, 1023, 0, 255));

  // MOVE INIMIGOS
  if (agora - ultimoMovInim >= velInim) {
    ultimoMovInim = agora;
    for (int i = 0; i < MAX_INIM; i++) {
      if (inimAtivo[i]) {
        inimCol[i]--;
        if (inimCol[i] < 0) {
          inimAtivo[i] = false;
          if (inimRow[i] == naveRow) {
            // Inimigo colidiu com a nave!
            vidas--;
            lcd.setCursor(0, naveRow);
            lcd.write(byte(3)); // explosão
            analogWrite(PINO_LED, 255);
            delay(100);
            analogWrite(PINO_LED, 0);
            if (vidas <= 0) {
              jogoAtivo = false;
              modoAtual = GAME_OVER_SCREEN;
            }
          }
        }
      }
    }
  }

  // MOVE BALA
  if (balAtivo && agora - ultimoMovBal >= 90) {
    ultimoMovBal = agora;
    balCol++;
    if (balCol >= 16) {
      balAtivo = false;
    } else {
      verificarColisao();
    }
  }

  // SPAWN DE INIMIGOS
  if (agora - ultimoSpawn >= velSpawn) {
    ultimoSpawn = agora;
    spawnarInimigo();
  }

  // AUTO-FIRE baseado no LDR
  // Quando LDR > 400 e passou o intervalo de fogo, atira automaticamente
  if (valorLDR > 400 && velFire > 0 && agora - ultimoAutoFire >= velFire) {
    ultimoAutoFire = agora;
    dispararBala();
  }
}

void desenharJogo() {
  limparFrame();

  // Nave (coluna 0)
  setChar(naveRow, 0, '\x00'); // custom char 0 = nave

  // Bala
  if (balAtivo)
    setChar(balRow, balCol, '\x01'); // custom char 1 = bala

  // Inimigos
  for (int i = 0; i < MAX_INIM; i++) {
    if (inimAtivo[i])
      setChar(inimRow[i], inimCol[i], '\x02'); // custom char 2 = inimigo
  }

  // HUD: Score e Vidas nos cantos (se não tiver inimigo lá)
  // Linha 0, colunas 12-15: score
  char sc[5];
  sprintf(sc, "S%02d", score);
  for (int i = 0; i < 3 && (12 + i) < 16; i++) {
    if (curFrame[0][12 + i] == ' ') // só mostra se não tem inimigo ali
      curFrame[0][12 + i] = sc[i];
  }
  // Linha 1, colunas 13-15: vidas como número
  char vd[4];
  sprintf(vd, "V%d", vidas);
  for (int i = 0; i < 2 && (14 + i) < 16; i++) {
    if (curFrame[1][14 + i] == ' ')
      curFrame[1][14 + i] = vd[i];
  }

  renderizarFrame();
}

void mostrarGameOver() {
  analogWrite(PINO_LED, 0);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("  GAME OVER!    ");
  lcd.setCursor(0, 1);
  lcd.print(" Score:");
  lcd.print(score);
  lcd.print("  SEL=ok  ");
}

// ============================================================
// ENTRADA/SAÍDA DE MODOS
// ============================================================
void entrarJogo() {
  modoAtual = JOGO;
  shipRow   = naveRow = 0;
  balAtivo  = false;
  for (int i = 0; i < MAX_INIM; i++) inimAtivo[i] = false;
  score     = 0;
  vidas     = 3;
  jogoAtivo = true;
  ultimoMovInim  = millis();
  ultimoSpawn    = millis();
  ultimoAutoFire = millis();

  carregarCharsJogo();
  forcarLimpezaFrame();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("  NAVE LDR!     ");
  lcd.setCursor(0, 1);
  lcd.print("LDR=disparo+vel ");
  delay(1800);
  lcd.clear();
  forcarLimpezaFrame();
}

void entrarMonitor() {
  modoAtual = MONITOR;
  analogWrite(PINO_LED, 0);
  carregarCharsMonitor();
  lcd.clear();
}

// ============================================================
// SETUP
// ============================================================
void setup() {
  pinMode(PINO_LED, OUTPUT);
  randomSeed(analogRead(A7)); // seed aleatório

  lcd.begin(16, 2);
  carregarCharsMonitor();

  // Animação de abertura
  lcd.setCursor(0, 0);
  lcd.print(">MONITOR DE LUZ<");
  lcd.setCursor(0, 1);
  lcd.print("  Projeto LDR   ");
  for (int brilho = 0; brilho <= 200; brilho += 20) {
    analogWrite(PINO_LED, brilho);
    delay(60);
  }
  for (int brilho = 200; brilho >= 0; brilho -= 20) {
    analogWrite(PINO_LED, brilho);
    delay(60);
  }
  delay(400);
  lcd.clear();

  // Inicializa média móvel
  int ini = analogRead(PINO_LDR);
  for (int i = 0; i < AMOSTRAS; i++) {
    buf[i]   = ini;
    somaLDR += ini;
  }

  // Inicializa frame buffers
  forcarLimpezaFrame();
  for (int r = 0; r < 2; r++)
    for (int c = 0; c < 16; c++)
      curFrame[r][c] = ' ';
}

// ============================================================
// LOOP PRINCIPAL
// ============================================================
void loop() {
  unsigned long agora = millis();

  // --- LEITURA DO LDR (sempre, em qualquer modo) ---
  if (agora - ultimaLeituraLDR >= INTERVALO_LDR) {
    ultimaLeituraLDR = agora;
    somaLDR -= buf[idxBuf];
    buf[idxBuf] = analogRead(PINO_LDR);
    somaLDR += buf[idxBuf];
    idxBuf = (idxBuf + 1) % AMOSTRAS;
    valorLDR = constrain(somaLDR / AMOSTRAS, 0, 1023);
  }

  // --- LÓGICA POR MODO ---
  if (modoAtual == MONITOR) {
    atualizarMonitor();
  } else if (modoAtual == JOGO) {
    atualizarJogo();
    desenharJogo();
  } else if (modoAtual == GAME_OVER_SCREEN) {
    mostrarGameOver();
  }

  // --- BOTÕES ---
  if (agora - ultimoBotao >= DEBOUNCE_BTN) {
    Botao b = lerBotao();

    // Detecta SELECT segurado por 2s para trocar de modo
    if (b == SELECT) {
      if (!selectEstaSegurado) {
        selectEstaSegurado = true;
        selectSegurouEm    = agora;
      } else if (agora - selectSegurouEm >= HOLD_SELECT_MS) {
        // Troca de modo!
        selectEstaSegurado = false;
        if (modoAtual == MONITOR) {
          entrarJogo();
        } else {
          entrarMonitor();
        }
        ultimoBotao = agora;
        return;
      }
    } else {
      selectEstaSegurado = false;
    }

    if (b != NENHUM && b != SELECT) {
      ultimoBotao = agora;

      if (modoAtual == MONITOR) {
        // Botões ajustam o limiar
        if      (b == CIMA)     { limiar += 50; }
        else if (b == BAIXO)    { limiar -= 50; }
        else if (b == DIREITA)  { limiar += 5;  }
        else if (b == ESQUERDA) { limiar -= 5;  }
        limiar = constrain(limiar, 0, 1023);
      } else if (modoAtual == JOGO) {
        // Botões controlam a nave
        if      (b == CIMA)    naveRow = 0;
        else if (b == BAIXO)   naveRow = 1;
        else if (b == DIREITA) dispararBala(); // tiro manual sempre disponível
      } else if (modoAtual == GAME_OVER_SCREEN) {
        // Qualquer botão volta ao monitor após game over
        entrarMonitor();
      }
    }
  }
}
