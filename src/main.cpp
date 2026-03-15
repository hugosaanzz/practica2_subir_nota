#include <Arduino.h>

// ==================================================
// DEFINICIÓN DE PINES
// ==================================================
#define PIN_LED 2
#define PIN_BOTON_SUBIR 18
#define PIN_BOTON_BAJAR 19

// ==================================================
// VARIABLES GLOBALES
// ==================================================
volatile float frecuencia = 2.0;        // Frecuencia inicial: 2 Hz (periodo 500ms)
volatile bool estadoLed = false;         // Estado actual del LED
volatile int contadorReboteSubir = 0;    // Contador para filtrar rebote (botón subir)
volatile int contadorReboteBajar = 0;    // Contador para filtrar rebote (botón bajar)
const int TIEMPO_REBOTE = 50;            // Tiempo mínimo entre pulsaciones válidas (en ms)

// Variables para control del timer
hw_timer_t *timer = NULL;
portMUX_TYPE timerMux = portMUX_INITIALIZER_UNLOCKED;

// ==================================================
// ISR DEL TIMER (se ejecuta cada 10ms)
// ==================================================
void IRAM_ATTR timerISR() {
  // Leer los botones (con lógica invertida por PULLUP: LOW = presionado)
  bool botonSubirPresionado = (digitalRead(PIN_BOTON_SUBIR) == LOW);
  bool botonBajarPresionado = (digitalRead(PIN_BOTON_BAJAR) == LOW);
  
  // ===== FILTRADO DE REBOTES =====
  // Botón SUBIR
  if (botonSubirPresionado) {
    if (contadorReboteSubir < TIEMPO_REBOTE) {
      contadorReboteSubir++;  // Incrementa mientras está presionado
    }
    // Si llega al tiempo de rebote, es una pulsación válida
    if (contadorReboteSubir == TIEMPO_REBOTE) {
      frecuencia += 0.5;  // Aumenta frecuencia en 0.5 Hz
      if (frecuencia > 10.0) frecuencia = 10.0;  // Límite máximo: 10 Hz
    }
  } else {
    contadorReboteSubir = 0;  // Reinicia si se suelta
  }
  
  // Botón BAJAR
  if (botonBajarPresionado) {
    if (contadorReboteBajar < TIEMPO_REBOTE) {
      contadorReboteBajar++;
    }
    if (contadorReboteBajar == TIEMPO_REBOTE) {
      frecuencia -= 0.5;  // Disminuye frecuencia en 0.5 Hz
      if (frecuencia < 0.5) frecuencia = 0.5;  // Límite mínimo: 0.5 Hz
    }
  } else {
    contadorReboteBajar = 0;
  }
  
  // ===== CONTROL DEL LED =====
  // Calcular el periodo en ms: periodo_ms = 1000 / frecuencia (en Hz)
  // El timer se dispara cada 10ms, así que necesitamos saber cuántos ticks para cambiar el LED
  static int contadorLed = 0;
  int ticksPorMedioPeriodo = static_cast<int>(500 / (frecuencia * 10));  // 500ms / (frecuencia * 10ms)
  
  contadorLed++;
  if (contadorLed >= ticksPorMedioPeriodo) {
    estadoLed = !estadoLed;          // Cambia estado del LED
    digitalWrite(PIN_LED, estadoLed); // Actualiza LED
    contadorLed = 0;                  // Reinicia contador
  }
}

// ==================================================
// SETUP
// ==================================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=================================");
  Serial.println("Práctica Subir Nota: LED con frecuencia variable");
  Serial.println("=================================");
  
  // Configurar pines
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BOTON_SUBIR, INPUT_PULLUP);
  pinMode(PIN_BOTON_BAJAR, INPUT_PULLUP);
  
  // Configurar timer
  // timerBegin(timer_id, prescaler, count_up)
  // Prescaler 80 -> frecuencia timer = 80MHz / 80 = 1MHz = 1 tick por microsegundo
  // Queremos interrupción cada 10ms = 10000 ticks
  timer = timerBegin(0, 80, true);
  timerAttachInterrupt(timer, &timerISR, true);
  timerAlarmWrite(timer, 10000, true);  // 10000 ticks = 10ms
  timerAlarmEnable(timer);
  
  Serial.println("✅ Timer configurado: interrupción cada 10ms");
  Serial.println("✅ Pines configurados:");
  Serial.println("   - LED: GPIO2");
  Serial.println("   - Botón SUBIR: GPIO18 (PULLUP)");
  Serial.println("   - Botón BAJAR: GPIO19 (PULLUP)");
  Serial.println("\n📊 Frecuencia inicial: 2.0 Hz");
  Serial.println("=================================\n");
}

// ==================================================
// LOOP PRINCIPAL
// ==================================================
void loop() {
  // Mostrar frecuencia actual cada 2 segundos
  static unsigned long lastSerial = 0;
  if (millis() - lastSerial > 2000) {
    lastSerial = millis();
    
    // Leer frecuencia de forma segura (desactivando interrupciones temporalmente)
    float freqActual;
    portENTER_CRITICAL(&timerMux);
    freqActual = frecuencia;
    portEXIT_CRITICAL(&timerMux);
    
    Serial.printf("📊 Frecuencia actual: %.2f Hz | Periodo: %.0f ms\n", 
                  freqActual, 1000.0 / freqActual);
  }
  
  delay(10);  // Pequeña pausa
}