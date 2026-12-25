
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pins and settings
const int SENSOR_PIN = 2;
const int TARGET_COUNT = 20;
const bool ACTIVE_LOW = false;

// Pendulum constants
const float L = 0.235;
const float PI_VALUE = 3.14;

// Interrupt variables
volatile int hitCount = 0;
volatile bool timerRunning = false;
volatile bool timerFinished = false;

volatile unsigned long startMicros = 0;
volatile unsigned long endMicros = 0;

unsigned long lastLcdUpdate = 0;


// Sensor interrupt function
void sensorISR() {

  if (timerFinished) return;

  unsigned long now = micros();

  hitCount++;

  if (hitCount == 1) {
    startMicros = now;
    timerRunning = true;
  }

  if (hitCount >= TARGET_COUNT) {
    endMicros = now;
    timerRunning = false;
    timerFinished = true;
  }
}


// Display measurement screen
void renderMeasurement(int count,
                       unsigned long elapsedMicros) {

  float oscillations = count / 2.0;
  float elapsedSeconds = elapsedMicros / 1000000.0;

  lcd.setCursor(0, 0);
  lcd.print("Osc: ");
  lcd.print(oscillations, 1);
  lcd.print("/10       ");

  lcd.setCursor(0, 1);
  lcd.print("Time: ");
  lcd.print(elapsedSeconds, 2);
  lcd.print(" s      ");
}


// Display final results
void showResults(float frequency, float gravity) {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("f = ");
  lcd.print(frequency, 2);
  lcd.print(" Hz");

  lcd.setCursor(0, 1);
  lcd.print("g = ");
  lcd.print(gravity, 2);
  lcd.print(" m/s2");
}


void setup() {

  Wire.begin();

  pinMode(SENSOR_PIN,
          ACTIVE_LOW ? INPUT_PULLUP : INPUT);

  lcd.init();
  lcd.backlight();

  // Project welcome screen
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("SMART PENDULUM");

  lcd.setCursor(0, 1);
  lcd.print("PROJECT");

  delay(3000);

  // Measurement starting screen
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Osc: 0.0/10");

  lcd.setCursor(0, 1);
  lcd.print("Time: 0.00 s");

  // Start sensor interrupt
  attachInterrupt(
    digitalPinToInterrupt(SENSOR_PIN),
    sensorISR,
    ACTIVE_LOW ? FALLING : RISING
  );
}


void loop() {

  // Safely copy interrupt variables
  noInterrupts();

  int countCopy = hitCount;

  bool runningCopy = timerRunning;
  bool finishedCopy = timerFinished;

  unsigned long startCopy = startMicros;
  unsigned long endCopy = endMicros;

  interrupts();


  // If 20 sensor readings are completed
  if (finishedCopy) {

    detachInterrupt(digitalPinToInterrupt(SENSOR_PIN));

    // Total measured time in seconds
    float totalTime =
      (endCopy - startCopy) / 1000000.0;

    // 20 sensor readings = 10 oscillations
    float T = totalTime / 10.0;

    // Frequency calculation
    float f = 1.0 / T;

    // Gravitational acceleration calculation
    float g =
      (4.0 * PI_VALUE * PI_VALUE * L) / (T * T);

    // Show final results
    showResults(f, g);

    // Keep results on LCD
    while (true) {
    }
  }


  // Update LCD every 50 milliseconds
  if (millis() - lastLcdUpdate >= 50) {

    lastLcdUpdate = millis();

    unsigned long elapsed = 0;

    if (runningCopy) {
      elapsed = micros() - startCopy;
    }

    renderMeasurement(countCopy, elapsed);
  }
}
