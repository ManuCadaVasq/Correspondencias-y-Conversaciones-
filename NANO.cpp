#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int pinLED    = 5;
const int pinBuzzer = 4;
const int pinTX_Voz = 7; // Envía voz al D3 del Uno
const int pinRX_Voz = 6; // Escucha voz desde el D2 del Uno

int notasB[] = { 165, 196, 220, 247, 262, 294, 330, 392, 440, 494, 587 };
const int totalEscalaB = 11;

byte ondaBaja[8]  = { B00000, B00000, B00000, B00100, B01110, B11111, B11111, B11111 };
byte ondaMedia[8] = { B00000, B00100, B01110, B11111, B11111, B11111, B11111, B11111 };
byte ondaAlta[8]  = { B00100, B01110, B11111, B11111, B11111, B11111, B11111, B11111 };

int pasoAnim = 0;
bool parEstabaHablando = false;
unsigned long inicioEscucha = 0;

void setup() {
  pinMode(pinLED, OUTPUT);
  pinMode(pinBuzzer, OUTPUT);
  pinMode(pinTX_Voz, OUTPUT);
  pinMode(pinRX_Voz, INPUT);

  digitalWrite(pinTX_Voz, LOW);
  randomSeed(analogRead(A0));

  lcd.init();
  lcd.backlight();
  lcd.createChar(0, ondaBaja);
  lcd.createChar(1, ondaMedia);
  lcd.createChar(2, ondaAlta);

  lcd.setCursor(0, 0);
  lcd.print("       .        ");
  lcd.setCursor(0, 1);
  lcd.print("                ");
}

void dibujarOndasCompletas() {
  lcd.setCursor(0, 0);
  for (int i = 0; i < 16; i++) lcd.write(byte((pasoAnim + i) % 3));
  lcd.setCursor(0, 1);
  for (int i = 0; i < 16; i++) lcd.write(byte((pasoAnim + i + 1) % 3));
  pasoAnim++;
}

void dibujarOndasTimidas() {
  lcd.setCursor(0, 0);
  lcd.print("    (o)  (o)    ");
  lcd.setCursor(0, 1);
  for (int i = 0; i < 16; i++) {
    if ((i + pasoAnim) % 2 == 0) lcd.write(byte(0));
    else lcd.print(" ");
  }
  pasoAnim++;
}

void dibujarPuntosSuspensivos() {
  lcd.setCursor(0, 0);
  int fase = pasoAnim % 4;
  if (fase == 0) lcd.print("                ");
  if (fase == 1) lcd.print("      .         ");
  if (fase == 2) lcd.print("      . .       ");
  if (fase == 3) lcd.print("      . . .     ");
  lcd.setCursor(0, 1);
  lcd.print("                ");
  pasoAnim++;
}

void responderFraseB(bool fueSusurro) {
  lcd.setCursor(0, 0);
  if (fueSusurro) lcd.print("    (o)  (o)    ");
  else            lcd.print("       .        ");
  lcd.setCursor(0, 1);
  lcd.print("                ");

  delay(fueSusurro ? random(2000, 3800) : random(1400, 4200));

  digitalWrite(pinTX_Voz, HIGH);
  digitalWrite(pinLED, HIGH);

  if (fueSusurro) {
    for (int i = 0; i < 2; i++) {
      dibujarOndasTimidas();
      tone(pinBuzzer, notasB[random(0, 3)], 30);
      delay(160);
    }
  } else {
    int intencion = random(0, 4);
    int numSilabas = (intencion == 3) ? random(7, 10) : random(3, 7);
    int idx = (intencion == 1) ? random(0, 4) : ((intencion == 2) ? random(6, 11) : random(2, 8));

    for (int i = 0; i < numSilabas; i++) {
      dibujarOndasCompletas();

      if (intencion == 1)      idx = constrain(idx + random(0, 3), 0, totalEscalaB - 1);
      else if (intencion == 2) idx = constrain(idx - random(0, 3), 0, totalEscalaB - 1);
      else                     idx = constrain(idx + random(-3, 4), 0, totalEscalaB - 1);

      int duracion = (i == numSilabas - 1) ? random(220, 400) : random(90, 240);
      tone(pinBuzzer, notasB[idx], duracion);
      delay(duracion + random(35, 130));
    }
  }

  noTone(pinBuzzer);
  digitalWrite(pinLED, LOW);
  digitalWrite(pinTX_Voz, LOW);
}

void loop() {
  bool parHablando = (digitalRead(pinRX_Voz) == HIGH);

  if (parHablando) {
    if (!parEstabaHablando) inicioEscucha = millis();
    parEstabaHablando = true;
    dibujarPuntosSuspensivos();
    delay(180);
  } 
  else if (parEstabaHablando) {
    parEstabaHablando = false;
    bool fueSusurro = ((millis() - inicioEscucha) < 500);
    responderFraseB(fueSusurro);
  } 
  else {
    lcd.setCursor(0, 0);
    lcd.print("       .        ");
    lcd.setCursor(0, 1);
    lcd.print("                ");
    delay(120);
  }
}