#include <Arduino.h>

// ================== Пины ==================
const int BUTTON_PIN = 4;   // INPUT_PULLUP, кнопка на GND (ручной тест)
const int MOSFET_PIN = 5;   // Затвор MOSFET -> клапан 12В

// ================== Состояние ==================
bool valveOpen = false;
uint32_t valveOpenedAt = 0;
const uint32_t VALVE_MAX_ON_MS = 300000UL; // Защита: 5 минут непрерывной работы

// ================== Управление клапаном ==================
void valveOn() {
  if (valveOpen) return;
  digitalWrite(MOSFET_PIN, HIGH); // Открываем клапан (подаем воздух)
  valveOpen = true;
  valveOpenedAt = millis();
  Serial.println("> VALVE ON (Air Blowing)");
}

void valveOff() {
  if (!valveOpen) return;
  digitalWrite(MOSFET_PIN, LOW);  // Закрываем клапан
  valveOpen = false;
  Serial.println("> VALVE OFF");
}

// ================== Заглушки для вашего кода движения ==================
// Замените их на реальное управление шаговиками
void moveTo(float x, float y, float feedrate) {
  // TODO: Вставьте сюда ваш код движения по осям X и Y
  // Например: stepperX.moveTo(x * STEPS_PER_MM); 
}

// ================== Парсер G-code ==================
bool parseParam(const String &line, char param, float &outVal) {
  int idx = line.indexOf(param);
  if (idx < 0) return false;
  int start = idx + 1;
  int end = start;
  while (end < (int)line.length() &&
         (isDigit(line[end]) || line[end] == '.' || line[end] == '-' || line[end] == '+')) {
    end++;
  }
  outVal = line.substring(start, end).toFloat();
  return true;
}

void handleGCode(String line) {
  line.trim();
  if (line.length() == 0 || line.startsWith(";") || line.startsWith("(")) return;

  char cmd = line[0];

  // ---------- M-команды (Клапан) ----------
  if (cmd == 'M') {
    float code = line.substring(1).toFloat();
    if (code == 3.0f || code == 4.0f) { 
      valveOn();  // M3 S1000 или M3 S400 -> Открыть клапан
      return; 
    }
    if (code == 5.0f) { 
      valveOff(); // M5 -> Закрыть клапан
      return; 
    }
    return;
  }

  // ---------- G-команды (Движение и паузы) ----------
  if (cmd == 'G') {
    float code = line.substring(1).toFloat();

    // G4 P0.2 -> Пауза (в Python это секунды, в Arduino millis)
    if (code == 4.0f) {
      float seconds = 0;
      if (parseParam(line, 'P', seconds)) {
        delay(seconds * 1000); 
      }
      return;
    }

    // G0 (холостой ход) и G1 (рисование)
    if (code == 0.0f || code == 1.0f) {
      float x = 0, y = 0, f = 0;
      bool hasX = parseParam(line, 'X', x);
      bool hasY = parseParam(line, 'Y', y);
      bool hasF = parseParam(line, 'F', f);
      
      // Вызываем функцию движения
      if (hasX || hasY || hasF) {
          moveTo(x, y, f);
      }
      return;
    }
  }
}

// ================== Приём G-code по Serial ==================
String rxBuf;

void pollSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      handleGCode(rxBuf);
      rxBuf = "";
    } else if (c != '\r') {
      rxBuf += c;
      if (rxBuf.length() > 100) rxBuf = ""; // защита от мусора
    }
  }
}

// ================== setup / loop ==================
void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(MOSFET_PIN, OUTPUT);
  digitalWrite(MOSFET_PIN, LOW);   // Клапан закрыт при старте

  Serial.println("Robot-graffiti ESP32 Ready.");
  Serial.println("Waiting for G-code...");
}

void loop() {
  pollSerial();

  // Ручной тест кнопкой (если зажать)
  if (digitalRead(BUTTON_PIN) == LOW) {
    valveOn();
  } else if (!valveOpen && digitalRead(BUTTON_PIN) == HIGH) {
    // Если кнопка отпущена, но клапан был открыт именно кнопкой, 
    // G-code сам решит, когда его закрыть.
  }

  // Защита от перегрева катушки (если открыт дольше 5 минут)
  if (valveOpen && (millis() - valveOpenedAt > VALVE_MAX_ON_MS)) {
    Serial.println("! Valve timeout - forcing OFF");
    valveOff();
  }
}