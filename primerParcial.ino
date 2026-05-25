// ============================================================
//  PROYECTO FINAL - SISTEMAS LÓGICOS
// ============================================================

// ---------- PINES ----------
const int ledVerdeCentro   = 2;
const int ledAzulDerArriba = 3;
const int ledAzulIzqArriba = 4;
const int ledRojoDerArriba = 5;   // Este
const int ledRojoIzqArriba = 6;   // Norte
const int ledAzulIzqAbajo  = 7;
const int ledAzulDerAbajo  = 8;
const int ledRojoDerAbajo  = 9;   // Sur
const int ledRojoIzqAbajo  = 10;  // Oeste
const int botonModo        = 11;
const int potenciometro    = A0;
const int ldrNorte         = A3;
const int ldrOeste         = A1;
const int ldrEste          = A2;
const int ldrSur           = A4;
const int sensorVibracion  = A5;

const int TODOS_LEDS[] = {
  ledVerdeCentro, ledAzulDerArriba, ledAzulIzqArriba,
  ledRojoDerArriba, ledRojoIzqArriba, ledAzulIzqAbajo,
  ledAzulDerAbajo, ledRojoDerAbajo, ledRojoIzqAbajo
};
const int N_LEDS = 9;


const int BARRA_DIAGONAL[] = {
  ledRojoIzqArriba, ledAzulIzqArriba, ledVerdeCentro,
  ledAzulDerAbajo, ledRojoDerAbajo
};
const int N_BARRA = 5;

// ---------- PARÁMETROS AJUSTABLES ----------
const float UMBRAL_LUX_EXTERNO = 65.0;  
const float UMBRAL_EQUILIBRIO  = 50.0;
const float UMBRAL_LUX_MAXIMA  = 300.0;
const float POT_LUX_MIN        = 80.0;
const float POT_LUX_MAX        = 450.0;

// (SW-18010P en reposo da ~1023)
const int   UMBRAL_VIBRACION   = 1020;
const unsigned long TIEMPO_ALERTA_VIB = 2000;
const unsigned long PERIODO_VIB       = 120;

// ---------- VARIABLES DE ESTADO ----------
int  modo           = 0;
bool estadoBotonAnt = HIGH;

unsigned long tParpadeoVerde     = 0;
bool estadoVerde                 = false;

unsigned long tParpadeoAlarma    = 0;
bool estadoAlarma                = false;
const unsigned long PERIODO_ALARMA = 150;

// Variables modo vibración
unsigned long tUltimaVibracion  = 0;  
unsigned long tParpadeoVib      = 0;
bool estadoVib                  = false;
bool vibracionActiva            = false;

unsigned long tUltimoBoton      = 0;
const unsigned long DEBOUNCE    = 50;
void setup() {
  Serial.begin(9600);

  for (int i = 0; i < N_LEDS; i++) {
    pinMode(TODOS_LEDS[i], OUTPUT);
    digitalWrite(TODOS_LEDS[i], LOW);
  }

  pinMode(botonModo, INPUT_PULLUP);

  Serial.println("=== PRIMER PARCIAL - SISTEMAS LOGICOS ===");
  Serial.println("Modo inicial: 0 - Busqueda de Intensidad Maxima");
  Serial.print("Umbral luz externa: "); Serial.print(UMBRAL_LUX_EXTERNO);
  Serial.print(" lux | Umbral equilibrio: "); Serial.print(UMBRAL_EQUILIBRIO);
  Serial.println(" lux");
}

void loop() {
  float luxNorte = leerLux(ldrNorte);
  float luxOeste = leerLux(ldrOeste);
  float luxEste  = leerLux(ldrEste);
  float luxSur   = leerLux(ldrSur);
  float luxMedia = (luxNorte + luxOeste + luxEste + luxSur) / 4.0;
  int   potRaw        = analogRead(potenciometro);
  float luxReferencia = map(potRaw, 0, 1023, (int)POT_LUX_MIN, (int)POT_LUX_MAX);
  int vibRaw = analogRead(sensorVibracion);
  bool estadoBotonAct = digitalRead(botonModo);
  if (estadoBotonAnt == HIGH && estadoBotonAct == LOW) {
    unsigned long ahora = millis();
    if (ahora - tUltimoBoton > DEBOUNCE) {
      tUltimoBoton = ahora;
      modo = (modo + 1) % 4;   
      apagarTodos();
      vibracionActiva = false;
      Serial.print(">>> Cambio de modo: ");
      Serial.println(modo);
    }
  }
  estadoBotonAnt = estadoBotonAct;


  switch (modo) {
    case 0: modoSeguidor(luxNorte, luxOeste, luxEste, luxSur, luxMedia); break;
    case 1: modoBarraIntensidad(luxMedia);                                break;
    case 2: modoAlarma(luxMedia, luxReferencia);                          break;
    case 3: modoVibracion(vibRaw);                                        break;
  }

  imprimirConsola(luxNorte, luxOeste, luxEste, luxSur, luxMedia, luxReferencia, vibRaw);

  delay(50);  
}

// ============================================================
// CONVERSIÓN ADC → LUX
// ============================================================
float leerLux(int pin) {
  double ldr_adc = analogRead(pin);
  float  v_adc   = ldr_adc * 5.0 / 1023.0;
  if (v_adc >= 4.99) return 9999.0;
  float lux = 50.0 * v_adc / (5.0 - v_adc);
  return lux;
}

// ============================================================
// MODO 0 — Búsqueda de intensidad máxima
// ============================================================
void modoSeguidor(float norte, float oeste, float este, float sur, float media) {
  float diffNS  = norte - sur;
  float diffEO  = este  - oeste;
  float maxDiff = max(abs(diffNS), abs(diffEO));

  bool hayLuzReal   = (media > UMBRAL_LUX_EXTERNO);
  bool enEquilibrio = (maxDiff <= UMBRAL_EQUILIBRIO) && hayLuzReal;

  if (enEquilibrio) {
    apagarTodos();
    unsigned long ahora = millis();
    if (ahora - tParpadeoVerde >= 1000) {
      tParpadeoVerde = ahora;
      estadoVerde    = !estadoVerde;
    }
    digitalWrite(ledVerdeCentro, estadoVerde ? HIGH : LOW);

  } else {
    digitalWrite(ledVerdeCentro, LOW);

    // -- Eje Norte–Sur --
    if (diffNS > UMBRAL_EQUILIBRIO) {
      // Gana Norte → color según luxNorte
      bool rojoNorte = (norte >= 400.0);
      digitalWrite(rojoNorte ? ledRojoIzqArriba : ledAzulIzqArriba, HIGH);
      digitalWrite(rojoNorte ? ledAzulIzqArriba : ledRojoIzqArriba, LOW);
      digitalWrite(ledRojoDerAbajo, LOW);
      digitalWrite(ledAzulDerAbajo, LOW);

    } else if (diffNS < -UMBRAL_EQUILIBRIO) {
      // Gana Sur → color según luxSur
      bool rojoSur = (sur >= 400.0);
      digitalWrite(rojoSur ? ledRojoDerAbajo : ledAzulDerAbajo, HIGH);
      digitalWrite(rojoSur ? ledAzulDerAbajo : ledRojoDerAbajo, LOW);
      digitalWrite(ledRojoIzqArriba, LOW);
      digitalWrite(ledAzulIzqArriba, LOW);

    } else {
      // Eje NS equilibrado → apagar ambos extremos
      digitalWrite(ledRojoIzqArriba, LOW);
      digitalWrite(ledAzulIzqArriba, LOW);
      digitalWrite(ledRojoDerAbajo,  LOW);
      digitalWrite(ledAzulDerAbajo,  LOW);
    }

    // -- Eje Este–Oeste --
    if (diffEO > UMBRAL_EQUILIBRIO) {
      // Gana Este → color según luxEste
      bool rojoEste = (este >= 400.0);
      digitalWrite(rojoEste ? ledRojoDerArriba : ledAzulDerArriba, HIGH);
      digitalWrite(rojoEste ? ledAzulDerArriba : ledRojoDerArriba, LOW);
      digitalWrite(ledRojoIzqAbajo, LOW);
      digitalWrite(ledAzulIzqAbajo, LOW);

    } else if (diffEO < -UMBRAL_EQUILIBRIO) {
      // Gana Oeste → color según luxOeste
      bool rojoOeste = (oeste >= 400.0);
      digitalWrite(rojoOeste ? ledRojoIzqAbajo : ledAzulIzqAbajo, HIGH);
      digitalWrite(rojoOeste ? ledAzulIzqAbajo : ledRojoIzqAbajo, LOW);
      digitalWrite(ledRojoDerArriba, LOW);
      digitalWrite(ledAzulDerArriba, LOW);

    } else {
      // Eje EO equilibrado → apagar ambos extremos
      digitalWrite(ledRojoDerArriba, LOW);
      digitalWrite(ledAzulDerArriba, LOW);
      digitalWrite(ledRojoIzqAbajo,  LOW);
      digitalWrite(ledAzulIzqAbajo,  LOW);
    }
  }
}
// ============================================================
// MODO 1 — Barra de intensidad lumínica
// ============================================================
void modoBarraIntensidad(float media) {
  int cantLeds = 0;

  if (media >= UMBRAL_LUX_EXTERNO) {
    cantLeds = map((int)media, (int)UMBRAL_LUX_EXTERNO, (int)UMBRAL_LUX_MAXIMA, 1, N_BARRA);
    cantLeds = constrain(cantLeds, 1, N_BARRA);
  }

  for (int i = 0; i < N_BARRA; i++) {
    digitalWrite(BARRA_DIAGONAL[i], (i < cantLeds) ? HIGH : LOW);
  }

  digitalWrite(ledAzulDerArriba, LOW);
  digitalWrite(ledRojoDerArriba, LOW);
  digitalWrite(ledAzulIzqAbajo,  LOW);
  digitalWrite(ledRojoIzqAbajo,  LOW);
}

// ============================================================
// MODO 2 — Alarma de intensidad lumínica
// ============================================================
void modoAlarma(float media, float luxRef) {
  if (media > luxRef) {
    unsigned long ahora = millis();
    if (ahora - tParpadeoAlarma >= PERIODO_ALARMA) {
      tParpadeoAlarma = ahora;
      estadoAlarma    = !estadoAlarma;
    }
    for (int i = 0; i < N_LEDS; i++) {
      digitalWrite(TODOS_LEDS[i], estadoAlarma ? HIGH : LOW);
    }
  } else {
    apagarTodos();
    estadoAlarma = false;
  }
}

// ============================================================
// MODO 3 — Detección de vibración
// ============================================================

void modoVibracion(int vibRaw) {
  unsigned long ahora = millis();
  if (vibRaw < UMBRAL_VIBRACION) {
    tUltimaVibracion = ahora;
    vibracionActiva  = true;
  }

  
  if (vibracionActiva) {
    if (ahora - tUltimaVibracion > TIEMPO_ALERTA_VIB) {
      
      vibracionActiva = false;
      estadoVib       = false;
      apagarTodos();
    } else {
      
      if (ahora - tParpadeoVib >= PERIODO_VIB) {
        tParpadeoVib = ahora;
        estadoVib    = !estadoVib;
      }
      for (int i = 0; i < N_LEDS; i++) {
        digitalWrite(TODOS_LEDS[i], estadoVib ? HIGH : LOW);
      }
    }
  } else {
    //espera
    apagarTodos();
  }
}

// ============================================================
// UTILIDADES
// ============================================================
void apagarTodos() {
  for (int i = 0; i < N_LEDS; i++) {
    digitalWrite(TODOS_LEDS[i], LOW);
  }
}

void imprimirConsola(float norte, float oeste, float este, float sur,
                     float media, float luxRef, int vibRaw) {
  Serial.print("MODO: ");     Serial.print(modo);
  Serial.print(" | N: ");     Serial.print(norte, 1);
  Serial.print(" | S: ");     Serial.print(sur,   1);
  Serial.print(" | E: ");     Serial.print(este,  1);
  Serial.print(" | O: ");     Serial.print(oeste, 1);
  Serial.print(" | Media: "); Serial.print(media, 1);
  Serial.print(" lux");

  if (modo == 0) {
    float diffNS  = norte - sur;
    float diffEO  = este  - oeste;
    bool  hayLuz  = (media > UMBRAL_LUX_EXTERNO);
    bool  equilib = (max(abs(diffNS), abs(diffEO)) <= UMBRAL_EQUILIBRIO) && hayLuz;
    Serial.print(" | dNS: ");       Serial.print(diffNS, 1);
    Serial.print(" | dEO: ");       Serial.print(diffEO, 1);
    Serial.print(" | UmbExt: ");    Serial.print(UMBRAL_LUX_EXTERNO, 0);
    Serial.print(" | UmbEq: ");     Serial.print(UMBRAL_EQUILIBRIO,  0);
    Serial.print(" | Estado: ");
    Serial.print(equilib ? "EQUILIBRIO" : (hayLuz ? "buscando..." : "sin luz ext."));
  }

  if (modo == 1) {
    Serial.print(" | UmbAmb: ");  Serial.print(UMBRAL_LUX_EXTERNO, 0);
    Serial.print(" | UmbMax: ");  Serial.print(UMBRAL_LUX_MAXIMA,  0);
  }

  if (modo == 2) {
    Serial.print(" | Ref pot: "); Serial.print(luxRef, 1);
    Serial.print(" | ALARMA: ");  Serial.print((media > luxRef) ? "ACTIVA" : "inactiva");
  }

  if (modo == 3) {
    Serial.print(" | VibRaw: ");  Serial.print(vibRaw);
    Serial.print(" | UmbVib: ");  Serial.print(UMBRAL_VIBRACION);
    Serial.print(" | VIBRACION: ");
    Serial.print(vibracionActiva ? "DETECTADA" : "en espera");
  }

  Serial.println();
}