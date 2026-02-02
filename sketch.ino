/* Название: Relay Boss v.1F2
Разработал: Игошин Ярослав Евгеньевич
Дата разработки: 01.02.2026
Описание: Это код прошивки для отладочной платы Arduino UNO с платой расширения (Arduino Keypad Shield) и платой модуля 2 реле (Relay Module).
Подключение: Плата расширения предварительно оснащается гнездами для подключения внешних модулей. Затем к плате расширения подключается модуль реле.
Схема подключения реле к Arduino:
|Название |Arduino  |Relay  |
|Общий    |GND      |GND    |
|Питание  |5V       |VCC    |
|Реле 1   |A1       |IN1    |
|Реле 2   |A2       |IN2    |*/
#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

// Определение пинов для управления реле
const int RELAY1_PIN = A1;
const int RELAY2_PIN = A2;

// Переменные
int keyPress;
int delayTime1 = 0;    // Задержка для реле 1
int delayTime2 = 0;    // Задержка для реле 2
bool relay1Active = false;
bool relay2Active = false;
bool systemActive = false;
int selectedRelay = 1; // 1 - реле 1, 2 - реле 2
int menuState = 0;     // 0 - выбор реле, 1 - установка задержки

// Переменные для неблокирующих задержек
unsigned long relay1StartTime = 0;
unsigned long relay2StartTime = 0;
bool relay1Pending = false;
bool relay2Pending = false;
bool relay1ShouldActivate = false;
bool relay2ShouldActivate = false;

void setup() {
  // Настройка пинов реле как выходов
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);
  
  // Выключение реле при старте (HIGH для активного LOW модуля)
  digitalWrite(RELAY1_PIN, HIGH);
  digitalWrite(RELAY2_PIN, HIGH);
  
  // Настройка LCD
  lcd.begin(16, 2);
  displayMainMenu();
}

void loop() {
  keyPress = analogRead(0);
  
  // Обработка нажатий кнопок
  if(keyPress < 65){          // Right
    handleRightButton();
  } else if(keyPress < 221){  // Up
    handleUpButton();
  } else if(keyPress < 395){  // Down
    handleDownButton();
  } else if(keyPress < 602){  // Left
    handleLeftButton();
  } else if(keyPress < 873){  // Select
    handleSelectButton();
  }
  
  // Управление реле с задержкой (неблокирующее)
  if (systemActive) {
    manageRelaysWithDelay();
  }
  
  // Обновление дисплея
  updateDisplay();
  
  delay(150); // Небольшая задержка для стабильности
}

void handleRightButton() {
  if (!systemActive) {
    if (menuState == 0) {
      selectedRelay = 2;
    }
  }
}

void handleLeftButton() {
  if (!systemActive) {
    if (menuState == 0) {
      selectedRelay = 1;
    }
  }
}

void handleUpButton() {
  if (!systemActive) {
    if (menuState == 0) {
      menuState = 1;
    } else {
      if (selectedRelay == 1) {
        delayTime1 = min(delayTime1 + 100, 10000);
      } else {
        delayTime2 = min(delayTime2 + 100, 10000);
      }
    }
  }
}

void handleDownButton() {
  if (!systemActive) {
    if (menuState == 1) {
      if (selectedRelay == 1) {
        delayTime1 = max(delayTime1 - 100, 0);
      } else {
        delayTime2 = max(delayTime2 - 100, 0);
      }
    } else {
      menuState = 0;
    }
  }
}

void handleSelectButton() {
  if (!systemActive) {
    // Включение реле с задержкой
    systemActive = true;
    activateRelaysWithDelay();
  } else {
    // Выключение реле
    systemActive = false;
    deactivateRelays();
  }
}

void activateRelaysWithDelay() {
  unsigned long currentTime = millis();
  
  // Настройка таймеров для реле
  if (delayTime1 == 0) {
    // Включить реле 1 сразу
    digitalWrite(RELAY1_PIN, LOW);
    relay1Active = true;
    relay1Pending = false;
  } else {
    // Запланировать включение реле 1 через delayTime1
    relay1StartTime = currentTime;
    relay1Pending = true;
    relay1ShouldActivate = true;
    relay1Active = false;
  }
  
  if (delayTime2 == 0) {
    // Включить реле 2 сразу
    digitalWrite(RELAY2_PIN, LOW);
    relay2Active = true;
    relay2Pending = false;
  } else {
    // Запланировать включение реле 2 через delayTime2
    relay2StartTime = currentTime;
    relay2Pending = true;
    relay2ShouldActivate = true;
    relay2Active = false;
  }
}

void manageRelaysWithDelay() {
  unsigned long currentTime = millis();
  
  // Управление реле 1
  if (relay1Pending && relay1ShouldActivate) {
    if (currentTime - relay1StartTime >= delayTime1) {
      digitalWrite(RELAY1_PIN, LOW);
      relay1Active = true;
      relay1Pending = false;
    }
  }
  
  // Управление реле 2
  if (relay2Pending && relay2ShouldActivate) {
    if (currentTime - relay2StartTime >= delayTime2) {
      digitalWrite(RELAY2_PIN, LOW);
      relay2Active = true;
      relay2Pending = false;
    }
  }
}

void deactivateRelays() {
  // Немедленное выключение обоих реле
  digitalWrite(RELAY1_PIN, HIGH);
  digitalWrite(RELAY2_PIN, HIGH);
  relay1Active = false;
  relay2Active = false;
  relay1Pending = false;
  relay2Pending = false;
  relay1ShouldActivate = false;
  relay2ShouldActivate = false;
}

void updateDisplay() {
  lcd.clear();
  
  if (!systemActive) {
    // Отображение меню настройки
    lcd.setCursor(0, 0);
    if (selectedRelay == 1) {
      lcd.print(">Relay1");
    } else {
      lcd.print(" Relay1");
    }
    
    lcd.setCursor(8, 0);
    if (selectedRelay == 2) {
      lcd.print(">Relay2");
    } else {
      lcd.print(" Relay2");
    }
    
    lcd.setCursor(0, 1);
    if (menuState == 0) {
      lcd.print("Set delay: ");
      if (selectedRelay == 1) {
        lcd.print(delayTime1);
      } else {
        lcd.print(delayTime2);
      }
      lcd.print("ms ");
    } else {
      lcd.print("Delay: ");
      if (selectedRelay == 1) {
        lcd.print(delayTime1);
      } else {
        lcd.print(delayTime2);
      }
      lcd.print("ms ");
      lcd.print("<->");
    }
  } else {
    // Отображение состояния работы
    lcd.setCursor(0, 0);
    lcd.print("SYSTEM ACTIVE");
    
    lcd.setCursor(0, 1);
    lcd.print("R1:");
    lcd.print(relay1Active ? "ON " : "OFF");
    lcd.print(" D:");
    lcd.print(delayTime1);
    
    lcd.setCursor(9, 1);
    lcd.print("R2:");
    lcd.print(relay2Active ? "ON " : "OFF");
  }
}
// Главное меню (показывается в самом начале)
void displayMainMenu() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Relay Boss v.1F2");
  lcd.setCursor(0, 1);
  lcd.print("Range: 0-10000ms");
  delay(2000);
}