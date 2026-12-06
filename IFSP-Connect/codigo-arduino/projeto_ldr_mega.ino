// ============================================================================
// PROJETO: Medidor Óptico Interativo com LDR, 16 LEDs (4 Fileiras) e Wi-Fi
// PLACA:   Arduino Mega 2560 + ESP8266 integrado (Mega Wi-Fi CH340)
//
// HARDWARE:
//   - Sensor LDR: pino analógico A8
//   - 16 LEDs (com resistor de 330 Ω cada): barra traseira (pinos pares 22 a 52)
//   - Comunicação interna Mega <-> ESP8266: Serial3 a 115200 baud
//
// COMO GRAVAR E USAR NA PLACA MEGA + WI-FI (Chaves DIP):
//   - Gravar PARTE 1 (Arduino Mega 2560):  chaves 3 e 4 em ON (resto OFF)
//   - Gravar PARTE 2 (Generic ESP8266):    chaves 5, 6 e 7 em ON (resto OFF)
//   - Rodar tudo (Mega + Wi-Fi + USB PC):  chaves 1, 2, 3 e 4 em ON (RXD3/TXD3 na pos. 3)
// ============================================================================


// ============================================================================
// PARTE 1: SISTEMA FÍSICO (ARDUINO MEGA 2560)
// ============================================================================
#if !defined(ESP8266)

const int PINO_LDR = A8;

const int NUM_FILEIRAS = 4;
const int LEDS_POR_FILEIRA = 4;
const int TOTAL_LEDS = NUM_FILEIRAS * LEDS_POR_FILEIRA; // 16 LEDs

// Ordem física das 4 fileiras (Branco -> Laranja -> Amarelo -> Verde)
const int PINOS_LEDS[NUM_FILEIRAS][LEDS_POR_FILEIRA] = {
  {22, 24, 26, 28}, // Fileira 1 (0%  - 25%)  - Branco (acende primeiro / apaga por último)
  {30, 32, 34, 36}, // Fileira 2 (26% - 50%)  - Laranja
  {38, 40, 42, 44}, // Fileira 3 (51% - 75%)  - Amarelo
  {46, 48, 50, 52}  // Fileira 4 (76% - 100%) - Verde (acende por último / apaga primeiro)
};

// Parâmetros de calibração (ajustáveis pelo site ou auto-calibração)
int pisoEscuro      = 25;  // Abaixo deste valor = 0% (todos os LEDs apagados no escuro)
int limiteCalibrado = 240; // Acima deste valor = 100% (todos os LEDs acesos na lanterna)
const int LIMITE_MIN = 10;
const int LIMITE_MAX = 1023;
const int PASSO_FINO = 5;
const int PASSO_LARGO = 20;

// Parâmetros de fluência (tempo em ms entre cada passo de LED)
const unsigned long TEMPO_AMOSTRA_MS = 20; // Taxa de leitura do LDR (50 Hz)
const unsigned long PASSO_SUBIDA_MS  = 22; // Velocidade orgânica ao acender
const unsigned long PASSO_DESCIDA_MS = 34; // Descida levemente mais suave ao apagar

// Leitura direta do A8 (mais luz = maior valor; escuro = menor valor, LEDs apagam).
// Se algum dia inverter resistor/LDR na protoboard, envie o comando INVERTER.
bool inverterSensor = false;

// Estado atual do sensor e dos LEDs
int leituraBrutaA8 = 0; // Leitura direta do pino A8 (0 a 1023)
int leituraLDR     = 0; // Leitura convertida (mais luz = maior valor)
int porcentagemLuz = 0;
int ledsAlvo       = 0;
int ledsVisuais    = 0;
int fileirasAcesas = 0;
int ultimaPctEnviada = -1;

unsigned long ultimoTempoAmostra = 0;
unsigned long ultimoPassoLED     = 0;
unsigned long ultimoEnvioUSB     = 0;
unsigned long ultimoEnvioWiFi    = 0;

String bufferWiFi = "";
String bufferUSB  = "";

// Lê 8 amostras rápidas do ADC para reduzir ruído elétrico sem travar o loop
int lerLDRBruto() {
  long soma = 0;
  for (int i = 0; i < 8; i++) {
    soma += analogRead(PINO_LDR);
  }
  leituraBrutaA8 = soma / 8;
  return inverterSensor ? (1023 - leituraBrutaA8) : leituraBrutaA8;
}

// Atualiza o estado físico dos 16 LEDs na ordem das 4 fileiras
void atualizarLEDs(int quantidade) {
  int indice = 0;
  for (int f = 0; f < NUM_FILEIRAS; f++) {
    for (int l = 0; l < LEDS_POR_FILEIRA; l++) {
      digitalWrite(PINOS_LEDS[f][l], (indice < quantidade) ? HIGH : LOW);
      indice++;
    }
  }
}

// Efeito visual de apresentação (onda suave que sobe do branco até o verde e volta)
void animacaoApresentacao() {
  for (int i = 0; i <= TOTAL_LEDS; i++) {
    atualizarLEDs(i);
    delay(22);
  }
  delay(120);
  for (int i = TOTAL_LEDS; i >= 0; i--) {
    atualizarLEDs(i);
    delay(25);
  }
  ledsVisuais = 0;
}

// Define o piso do escuro ao ligar e prepara a faixa para detectar a lanterna
void calibrarInicial() {
  leituraLDR = lerLDRBruto();
  pisoEscuro = constrain(min(leituraLDR + 15, 200), 0, 800);
  limiteCalibrado = constrain(max(leituraLDR, pisoEscuro + 180), pisoEscuro + 40, LIMITE_MAX);
}

// Define a luminosidade atual (ex: lanterna) como novo máximo de referência (100%)
void autoCalibrar() {
  leituraLDR = lerLDRBruto();
  limiteCalibrado = constrain(leituraLDR, pisoEscuro + 40, LIMITE_MAX);
}

// Envia o estado atual em JSON usando buffer fixo (inclui 'raw' direto do A8 p/ debug no Monitor Serial)
void enviarDadosSite(bool paraUSB = true, bool paraWiFi = true) {
  char json[128];
  snprintf(json, sizeof(json),
           "{\"ldr\":%d,\"raw\":%d,\"min\":%d,\"max\":%d,\"pct\":%d,\"leds\":%d,\"fileiras\":%d}",
           leituraLDR, leituraBrutaA8, pisoEscuro, limiteCalibrado, porcentagemLuz, ledsVisuais, fileirasAcesas);

  if (paraUSB)  Serial.println(json);
  if (paraWiFi) Serial3.println(json);
}

// Interpreta comandos recebidos do site (Serial3) ou do PC (Serial USB)
void aplicarComandoSite(String cmd) {
  cmd.trim();
  cmd.toUpperCase();
  if (cmd.length() == 0) return;

  if (cmd == "UP")          limiteCalibrado += PASSO_FINO;
  else if (cmd == "DOWN")   limiteCalibrado -= PASSO_FINO;
  else if (cmd == "RIGHT")  limiteCalibrado += PASSO_LARGO;
  else if (cmd == "LEFT")   limiteCalibrado -= PASSO_LARGO;
  else if (cmd == "TESTE")  animacaoApresentacao();
  else if (cmd == "ZERO") {
    leituraLDR = lerLDRBruto();
    pisoEscuro = constrain(leituraLDR + 25, 0, limiteCalibrado - 40);
  } else if (cmd == "INVERTER") {
    inverterSensor = !inverterSensor;
    calibrarInicial();
  } else if (cmd == "AUTO" || cmd == "SELECT") {
    autoCalibrar();
  } else if (cmd.startsWith("MIN:")) {
    int val = cmd.substring(4).toInt();
    pisoEscuro = constrain(val, 0, limiteCalibrado - 20);
  } else if (cmd.startsWith("MAX:")) {
    int val = cmd.substring(4).toInt();
    if (val > 0) limiteCalibrado = val;
  } else if (cmd.toInt() > 0) {
    limiteCalibrado = cmd.toInt();
  }

  limiteCalibrado = constrain(limiteCalibrado, max(LIMITE_MIN, pisoEscuro + 20), LIMITE_MAX);
  enviarDadosSite();
}

// Leitura não-bloqueante de comandos linha a linha
void lerPortaSerial(Stream &porta, String &buffer) {
  while (porta.available() > 0) {
    char c = (char)porta.read();
    if (c == '\n' || c == '\r') {
      if (buffer.length() > 0) {
        aplicarComandoSite(buffer);
        buffer = "";
      }
    } else if (buffer.length() < 32) {
      buffer += c;
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial3.begin(115200);
  bufferWiFi.reserve(32);
  bufferUSB.reserve(32);

  for (int f = 0; f < NUM_FILEIRAS; f++) {
    for (int l = 0; l < LEDS_POR_FILEIRA; l++) {
      pinMode(PINOS_LEDS[f][l], OUTPUT);
      digitalWrite(PINOS_LEDS[f][l], LOW);
    }
  }

  // Teste visual rápido na inicialização e define o piso escuro para não piscar no ambiente
  animacaoApresentacao();
  calibrarInicial();
  Serial.println(F("=== MONITOR SERIAL (115200 baud) - Comandos: AUTO, ZERO, INVERTER, UP, DOWN, MAX:valor ==="));
}

void loop() {
  unsigned long agora = millis();

  // 1. Escuta comandos remotos em tempo real (Site via Serial3 e PC via USB)
  lerPortaSerial(Serial3, bufferWiFi);
  lerPortaSerial(Serial, bufferUSB);

  // 2. Amostragem periódica com filtro exponencial (EMA) para leitura orgânica e estável
  if (agora - ultimoTempoAmostra >= TEMPO_AMOSTRA_MS) {
    ultimoTempoAmostra = agora;

    int leituraAtual = lerLDRBruto();
    leituraLDR = (leituraLDR * 7 + leituraAtual * 3) / 10;

    porcentagemLuz = map(leituraLDR, pisoEscuro, limiteCalibrado, 0, 100);
    porcentagemLuz = constrain(porcentagemLuz, 0, 100);
    ledsAlvo = map(porcentagemLuz, 0, 100, 0, TOTAL_LEDS);
  }

  // 3. Transição fluida dos LEDs (avança/recua 1 LED por vez com desaceleração suave)
  if (ledsVisuais != ledsAlvo) {
    int distancia = abs(ledsAlvo - ledsVisuais);
    unsigned long intervaloBase = (ledsAlvo > ledsVisuais) ? PASSO_SUBIDA_MS : PASSO_DESCIDA_MS;

    // Quando o salto é grande, acompanha mais rápido; nos últimos LEDs, desacelera naturalmente
    unsigned long intervalo = (distancia > 4) ? (intervaloBase / 2) : intervaloBase;

    if (agora - ultimoPassoLED >= intervalo) {
      ultimoPassoLED = agora;
      ledsVisuais += (ledsAlvo > ledsVisuais) ? 1 : -1;
      fileirasAcesas = (ledsVisuais + LEDS_POR_FILEIRA - 1) / LEDS_POR_FILEIRA;
      atualizarLEDs(ledsVisuais);
    }
  }

  // 4. Atualiza a USB (imediato quando muda a luz, ou a cada 250ms para Monitor Serial legível) e Wi-Fi (180ms)
  if ((porcentagemLuz != ultimaPctEnviada && agora - ultimoEnvioUSB >= 60) || (agora - ultimoEnvioUSB >= 250)) {
    ultimoEnvioUSB = agora;
    ultimaPctEnviada = porcentagemLuz;
    enviarDadosSite(true, false);
  }
  if (agora - ultimoEnvioWiFi >= 180) {
    ultimoEnvioWiFi = agora;
    enviarDadosSite(false, true);
  }
}


// ============================================================================
// PARTE 2: MÓDULO WI-FI E PAINEL WEB (ESP8266 INTEGRADO)
// Cria a rede "Projeto_LDR_Laser" (IP: http://192.168.4.1) e disponibiliza
// as rotas REST (/status e /cmd) com CORS liberado para integração externa.
// ============================================================================
#else

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

ESP8266WebServer server(80);

const char* AP_SSID  = "Projeto_LDR_Laser";
const char* AP_SENHA = "12345678";

String ultimoJsonSistema = "{\"ldr\":0,\"max\":240,\"pct\":0,\"leds\":0,\"fileiras\":0}";
String bufferSerial = "";

const char PAGINA_SITE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Calibrador LDR + 16 LEDs</title>
  <style>
    * { box-sizing: border-box; font-family: system-ui, sans-serif; }
    body { background: #0f172a; color: #f8fafc; margin: 0; padding: 20px; display: flex; justify-content: center; }
    .card { background: #1e293b; border-radius: 16px; padding: 24px; width: 100%; max-width: 460px; box-shadow: 0 12px 30px rgba(0,0,0,0.4); }
    .header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 16px; }
    h1 { margin: 0; font-size: 1.25rem; color: #38bdf8; }
    .status-dot { font-size: 0.75rem; color: #94a3b8; display: flex; align-items: center; gap: 6px; }
    .dot { width: 9px; height: 9px; border-radius: 50%; background: #ef4444; }
    .dot.online { background: #22c55e; box-shadow: 0 0 8px #22c55e; }
    .stats { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; margin-bottom: 16px; }
    .stat-box { background: #0f172a; padding: 12px; border-radius: 10px; text-align: center; border: 1px solid #334155; }
    .stat-label { font-size: 0.8rem; color: #94a3b8; display: block; }
    .stat-val { font-size: 1.7rem; font-weight: 700; }
    .bar-wrap { background: #0f172a; border-radius: 10px; height: 28px; overflow: hidden; border: 1px solid #334155; position: relative; margin-bottom: 16px; }
    .bar-fill { background: linear-gradient(90deg, #ffffff, #f97316, #eab308, #22c55e); height: 100%; width: 0%; transition: width 0.12s ease-out; }
    .bar-text { position: absolute; inset: 0; display: flex; align-items: center; justify-content: center; font-weight: 700; text-shadow: 0 1px 3px #000; }
    .rows { display: flex; flex-direction: column; gap: 8px; margin-bottom: 18px; background: #0f172a; padding: 14px; border-radius: 10px; border: 1px solid #334155; }
    .row { display: flex; justify-content: space-around; }
    .led { width: 24px; height: 24px; border-radius: 50%; background: #1e293b; border: 2px solid #475569; transition: 0.12s ease; }
    .r1 .led.on { background: #ffffff; border-color: #ffffff; box-shadow: 0 0 14px #ffffff; }
    .r2 .led.on { background: #f97316; border-color: #fdba74; box-shadow: 0 0 10px #f97316; }
    .r3 .led.on { background: #eab308; border-color: #fde047; box-shadow: 0 0 10px #eab308; }
    .r4 .led.on { background: #22c55e; border-color: #86efac; box-shadow: 0 0 10px #22c55e; }
    .btn-grid { display: grid; grid-template-columns: repeat(4, 1fr); gap: 8px; margin-bottom: 10px; }
    .btn-actions { display: grid; grid-template-columns: 2fr 1fr; gap: 8px; margin-bottom: 12px; }
    button { background: #334155; color: #fff; border: none; padding: 12px 8px; border-radius: 8px; font-weight: 600; cursor: pointer; transition: 0.12s; }
    button:hover { background: #475569; }
    button:active { transform: scale(0.97); }
    .btn-auto { background: #0284c7; }
    .btn-auto:hover { background: #0369a1; }
    .btn-teste { background: #6366f1; }
    .btn-teste:hover { background: #4f46e5; }
    .custom-set { display: flex; gap: 8px; }
    input { flex: 1; background: #0f172a; border: 1px solid #334155; color: #fff; padding: 10px; border-radius: 8px; }
    .btn-apply { background: #16a34a; padding: 10px 16px; }
  </style>
</head>
<body>
  <div class="card">
    <div class="header">
      <h1>Calibrador LDR + 16 LEDs</h1>
      <div class="status-dot"><span class="dot" id="dot"></span><span id="conn">Conectando</span></div>
    </div>
    <div class="stats">
      <div class="stat-box"><span class="stat-label">Luz Atual (LDR)</span><span class="stat-val" id="ldr">0</span></div>
      <div class="stat-box"><span class="stat-label">Máximo Calibrado</span><span class="stat-val" id="max">240</span></div>
    </div>
    <div class="bar-wrap"><div class="bar-fill" id="bar"></div><div class="bar-text" id="pct">0%</div></div>
    <div class="rows" id="ledsContainer"></div>
    <div class="btn-grid">
      <button onclick="cmd('LEFT')">-20</button>
      <button onclick="cmd('DOWN')">-5</button>
      <button onclick="cmd('UP')">+5</button>
      <button onclick="cmd('RIGHT')">+20</button>
    </div>
    <div class="btn-actions">
      <button class="btn-auto" onclick="cmd('AUTO')">Auto-Calibrar</button>
      <button class="btn-teste" onclick="cmd('TESTE')">Testar LEDs</button>
    </div>
    <div class="custom-set">
      <input type="number" id="novoMax" placeholder="Ex: 100" min="10" max="1023">
      <button class="btn-apply" onclick="definirMax()">Definir Máx</button>
    </div>
  </div>
  <script>
    const cont = document.getElementById('ledsContainer');
    for (let f = 1; f <= 4; f++) {
      const row = document.createElement('div');
      row.className = 'row r' + f;
      for (let l = 1; l <= 4; l++) {
        const dot = document.createElement('div');
        dot.className = 'led';
        dot.id = 'led' + ((f - 1) * 4 + l);
        row.appendChild(dot);
      }
      cont.appendChild(row);
    }

    async function cmd(c) {
      const r = await fetch('/cmd?c=' + encodeURIComponent(c));
      atualizarUI(await r.json());
    }
    function definirMax() {
      const v = document.getElementById('novoMax').value;
      if (v) cmd('MAX:' + v);
    }
    function setOnline(ok) {
      document.getElementById('dot').classList.toggle('online', ok);
      document.getElementById('conn').textContent = ok ? 'Online' : 'Sem sinal';
    }
    function atualizarUI(d) {
      if (!d || d.ldr === undefined) return;
      setOnline(true);
      document.getElementById('ldr').textContent = d.ldr;
      document.getElementById('max').textContent = d.max;
      document.getElementById('pct').textContent = d.pct + '%';
      document.getElementById('bar').style.width = d.pct + '%';
      for (let i = 1; i <= 16; i++) {
        document.getElementById('led' + i).classList.toggle('on', i <= d.leds);
      }
    }
    setInterval(async () => {
      try {
        const r = await fetch('/status');
        atualizarUI(await r.json());
      } catch (e) {
        setOnline(false);
      }
    }, 180);
  </script>
</body>
</html>
)rawliteral";

void liberarCORS() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
}

void setup() {
  Serial.begin(115200);
  bufferSerial.reserve(128);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_SENHA);

  server.on("/", HTTP_GET, []() {
    liberarCORS();
    server.send_P(200, "text/html", PAGINA_SITE);
  });

  server.on("/status", HTTP_GET, []() {
    liberarCORS();
    server.send(200, "application/json", ultimoJsonSistema);
  });

  server.on("/cmd", HTTP_GET, []() {
    liberarCORS();
    if (server.hasArg("c")) {
      Serial.println(server.arg("c"));
      delay(25);
    }
    server.send(200, "application/json", ultimoJsonSistema);
  });

  server.begin();
}

void loop() {
  server.handleClient();

  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      bufferSerial.trim();
      if (bufferSerial.startsWith("{") && bufferSerial.endsWith("}")) {
        ultimoJsonSistema = bufferSerial;
      }
      bufferSerial = "";
    } else if (bufferSerial.length() < 128) {
      bufferSerial += c;
    }
  }
}

#endif
