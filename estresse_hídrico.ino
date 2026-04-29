// Projeto: Monitoramento de Microclima para Detecção de Estresse Hídrico em Plantas
// Autores: Bernardo Cicchelli, Cauan Magalhaes, Felipe Siaba
// IBMEC - Sistemas Embarcados

#include <LiquidCrystal.h>
#include <DHT.h>
#include <math.h>

// ─── Pinos ───────────────────────────────────────────
#define DHT_PIN        2
#define DHT_TYPE       DHT11
#define LDR_PIN        A0
#define NTC_PIN        A1
#define BUZZER_PIN     8
#define LCD_BKL_PIN    9    // pino PWM do backlight do LCD
#define LCD_BKL_VAL    80   // brilho do LCD (0–255)

// LCD: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(12, 11, 5, 4, 3, 6);
DHT dht(DHT_PIN, DHT_TYPE);

// ─── Constantes NTC ──────────────────────────────────
#define RESISTOR_NTC  10000.0f  // resistor em série 10kΩ
#define BETA          3950.0f   // coeficiente Beta do NTC 10k
#define TEMP_NOMINAL  25.0f     // temperatura nominal (°C)
#define R_NOMINAL     10000.0f  // resistência nominal a 25°C

// ─── Limiares de alerta ──────────────────────────────
#define TEMP_MAX  30.0f  // °C — acima disso aumenta risco de estresse hídrico
#define TEMP_MIN  10.0f  // °C — abaixo disso risco de dano por frio à planta
#define UMID_MAX  85.0f  // % — umidade alta pode favorecer fungos e apodrecimento
#define UMID_MIN  50.0f  // % — umidade baixa indica possível déficit hídrico no ar
#define LUZ_MAX   950    // valor bruto A0 — excesso de radiação eleva temperatura foliar (Still et al., 2022)

// ─── Temporização ────────────────────────────────────
#define DISPLAY_INTERVAL  3000UL  // ms entre rotação de telas no LCD
#define LOOP_DELAY        500     // ms por ciclo do loop principal

// ─── Variáveis de controle ───────────────────────────
static unsigned long ultimoDisplay = 0;
static uint8_t       telaAtual     = 0;
static bool          alertaAtivo   = false;

// ─── Setup ───────────────────────────────────────────
void setup() {
  Serial.begin(9600);
  dht.begin();

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  analogWrite(LCD_BKL_PIN, LCD_BKL_VAL);
  lcd.begin(16, 2);
  lcd.print(F("Monit. Plantas"));
  lcd.setCursor(0, 1);
  lcd.print(F("Iniciando..."));
  delay(2000);
  lcd.clear();

  Serial.println(F("=== Monitor de Estresse Hidrico em Plantas ==="));
  Serial.println(F("Temp.Amb | Umid.Amb | Temp.Planta | Luminosidade | Status"));
}

// ─── Leitura do NTC ──────────────────────────────────
float lerTemperaturaPlanta() {
  // Mede a temperatura superficial proxima a planta via divisor de tensao com NTC
  // Complementa o DHT11 para calcular o diferencial termico (Jones, 2024)
  int raw = analogRead(NTC_PIN);
  if (raw == 0) return -99;

  float tensao     = raw * (5.0f / 1023.0f);
  float resistencia = RESISTOR_NTC * (5.0f / tensao - 1.0f);

  float tempK = 1.0f / (
    (1.0f / (TEMP_NOMINAL + 273.15f)) +
    (1.0f / BETA) * log(resistencia / R_NOMINAL)
  );

  return tempK - 273.15f;
}

// ─── Status geral ────────────────────────────────────
String avaliarStatus(float tempAmb, float umid, float tempPlanta, int luz) {
  // Avalia o microclima ao redor da planta com base nos limiares definidos
  // Temperatura elevada pode indicar reducao da transpiracao e estresse hidrico (Gonzalez-Dugo et al., 2021)
  if (tempAmb > TEMP_MAX || tempPlanta > TEMP_MAX) return "ALERTA:CALOR";
  if (tempAmb < TEMP_MIN || tempPlanta < TEMP_MIN) return "ALERTA:FRIO";
  if (umid > UMID_MAX)                             return "ALERTA:UMIDO";
  if (umid < UMID_MIN)                             return "ALERTA:SECO";  // baixa umidade favorece estresse hidrico
  if (luz > LUZ_MAX)                               return "ALERTA:LUZ";   // excesso de radiacao eleva temperatura foliar
  return "OK";
}

// ─── Buzzer de alerta ────────────────────────────────
void tocarAlerta(bool ativo) {
  // Emite sinal sonoro quando o microclima sai dos limites seguros para a planta
  if (ativo) {
    tone(BUZZER_PIN, 1000, 300);
  } else {
    noTone(BUZZER_PIN);
  }
}

// ─── Loop principal ──────────────────────────────────
void loop() {
  float tempAmb    = dht.readTemperature();
  float umid       = dht.readHumidity();
  float tempPlanta = lerTemperaturaPlanta();
  int   luz        = analogRead(LDR_PIN);

  // Verifica leitura do DHT11 — sensor de referencia do microclima
  if (isnan(tempAmb) || isnan(umid)) {
    lcd.clear();
    lcd.print(F("Erro no DHT11"));
    Serial.println(F("ERRO: DHT11 nao respondeu"));
    delay(2000);
    return;
  }

  const String status = avaliarStatus(tempAmb, umid, tempPlanta, luz);
  alertaAtivo = !status.startsWith("OK");
  tocarAlerta(alertaAtivo);

  // ─── Serial Monitor — registro do microclima ─────
  Serial.print(tempAmb);    Serial.print(F("°C | "));
  Serial.print(umid);       Serial.print(F("% | "));
  Serial.print(tempPlanta); Serial.print(F("°C | "));
  Serial.print(luz);        Serial.print(F(" | "));
  Serial.println(status);

  // ─── LCD: alterna telas a cada DISPLAY_INTERVAL ms ──
  if (millis() - ultimoDisplay >= DISPLAY_INTERVAL) {
    ultimoDisplay = millis();
    lcd.clear();

    switch (telaAtual) {
      case 0:
        // Tela 1: temperatura e umidade do microclima (referencia ambiental)
        lcd.setCursor(0, 0);
        lcd.print(F("Amb:"));
        lcd.print(tempAmb, 1);
        lcd.print((char)223);
        lcd.print('C');
        lcd.setCursor(0, 1);
        lcd.print(F("Umid:"));
        lcd.print(umid, 1);
        lcd.print('%');
        break;

      case 1:
        // Tela 2: temperatura proxima a planta e luminosidade
        lcd.setCursor(0, 0);
        lcd.print(F("Planta:"));
        lcd.print(tempPlanta, 1);
        lcd.print((char)223);
        lcd.print('C');
        lcd.setCursor(0, 1);
        lcd.print(F("Luz:"));
        lcd.print(luz);
        break;

      case 2:
        // Tela 3: status geral do monitoramento de estresse hidrico
        lcd.setCursor(0, 0);
        lcd.print(F("Status:"));
        lcd.setCursor(0, 1);
        lcd.print(status);
        break;
    }

    telaAtual = (telaAtual + 1) % 3;
  }

  delay(LOOP_DELAY);
}
