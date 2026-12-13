#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int pinLED    = 5;
const int pinBuzzer = 6;
const int pinTX_Voz = 2; // Envía voz al D6 del Nano
const int pinRX_Voz = 3; // Escucha voz desde el D7 del Nano

const int pinVCC  = 10;
const int pinTrig = 11;
const int pinEcho = 12;
const int pinGND  = 13;

// Distancias en cm:
// > 45 cm: Lejos (charla normal)
// 25 a 45 cm: Observados (ojos abiertos + susurro)
// < 25 cm: Muy cerca (ojos cerrados + silencio)
const int DIST_OJOS_ABIERTOS = 45;
const int DIST_OJOS_CERRADOS = 25;

int notasA[] = { 440, 494, 523, 587, 659, 784, 880, 988, 1047, 1175, 1319 };
const int totalEscalaA = 11;

byte ondaBaja[8]  = { B00000, B00000, B00000, B00100, B01110, B11111, B11111, B11111 };
byte ondaMedia[8] = { B00000, B00100, B01110, B11111, B11111, B11111, B11111, B11111 };
byte ondaAlta[8]  = { B00100, B01110, B11111, B11111, B11111, B11111, B11111, B11111 };

int pasoAnim = 0;
bool parEstabaHablando = false;
bool estabaDormido = false;

void setup() {
  pinMode(pinLED, OUTPUT);
  pinMode(pinBuzzer, OUTPUT);
  pinMode(pinTX_Voz, OUTPUT);
  pinMode(pinRX_Voz, INPUT);

  pinMode(pinVCC, OUTPUT);
  pinMode(pinGND, OUTPUT);
  digitalWrite(pinVCC, HIGH);
  digitalWrite(pinGND, LOW);

  pinMode(pinTrig, OUTPUT);
  pinMode(pinEcho, INPUT);

  digitalWrite(pinTX_Voz, LOW);
  randomSeed(analogRead(A0));

  lcd.init();
  lcd.backlight();
  lcd.createChar(0, ondaBaja);
  lcd.createChar(1, ondaMedia);
  lcd.createChar(2, ondaAlta);

  delay(200);
  emitirFraseA();
}

long leerDistanciaCm() {
  digitalWrite(pinTrig, LOW);
  delayMicroseconds(2);
  digitalWrite(pinTrig, HIGH);
  delayMicroseconds(10);
  digitalWrite(pinTrig, LOW);

  long duracion = pulseIn(pinEcho, HIGH, 20000);
  if (duracion == 0) return 999;
  long cm = duracion / 58;
  if (cm <= 2) return 999; // Ignora ruido falso de 0-2 cm
  return cm;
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

void dibujarPuntosSuspensivos(long cm) {
  lcd.setCursor(0, 0);
  if (cm < DIST_OJOS_CERRADOS) {
    lcd.print("    [-]  [-]    ");
  } else if (cm <= DIST_OJOS_ABIERTOS) {
    lcd.print("    (o)  (o)    ");
  } else {
    int fase = pasoAnim % 4;
    if (fase == 0) lcd.print("                ");
    if (fase == 1) lcd.print("      .         ");
    if (fase == 2) lcd.print("      . .       ");
    if (fase == 3) lcd.print("      . . .     ");
  }
  lcd.setCursor(0, 1);
  lcd.print("                ");
  pasoAnim++;
}

void mostrarEstadoQuieto(long cm) {
  lcd.setCursor(0, 0);
  if (cm < DIST_OJOS_CERRADOS) {
    lcd.print("    [-]  [-]    "); // Ojos cerrados
  } else if (cm <= DIST_OJOS_ABIERTOS) {
    lcd.print("    (o)  (o)    "); // Ojos alerta
  } else {
    lcd.print("       .        "); // Punto reposo lejos
  }
  lcd.setCursor(0, 1);
  lcd.print("                ");
}

void emitirFraseA() {
  long cm = leerDistanciaCm();

  if (cm < DIST_OJOS_CERRADOS) {
    estabaDormido = true;
    mostrarEstadoQuieto(cm);
    return;
  }

  bool modoSusurro = (cm <= DIST_OJOS_ABIERTOS);
  int espera = modoSusurro ? random(2200, 4000) : random(1200, 3600);
  int t = 0;

  while (t < espera) {
    cm = leerDistanciaCm();
    if (cm < DIST_OJOS_CERRADOS) {
      estabaDormido = true;
      mostrarEstadoQuieto(cm);
      return;
    }
    modoSusurro = (cm <= DIST_OJOS_ABIERTOS);
    mostrarEstadoQuieto(cm);
    delay(120);
    t += 120;
  }

  estabaDormido = false;
  digitalWrite(pinTX_Voz, HIGH);
  digitalWrite(pinLED, HIGH);

  if (modoSusurro) {
    // Susurro tímido con ojos abiertos
    for (int i = 0; i < 2; i++) {
      if (leerDistanciaCm() < DIST_OJOS_CERRADOS) {
        estabaDormido = true;
        break;
      }
      dibujarOndasTimidas();
      tone(pinBuzzer, notasA[random(0, 3)], 30);
      delay(160);
    }
  } else {
    // Conversación libre
    int intencion = random(0, 4);
    int numSilabas = (intencion == 3) ? random(7, 11) : random(3, 7);
    int idx = (intencion == 1) ? random(0, 4) : ((intencion == 2) ? random(6, 11) : random(2, 8));

    for (int i = 0; i < numSilabas; i++) {
      long dActual = leerDistanciaCm();

      // Si alguien se acerca de golpe, cierra los ojos y se calla en seco
      if (dActual < DIST_OJOS_CERRADOS) {
        estabaDormido = true;
        mostrarEstadoQuieto(dActual);
        break;
      }

      if (dActual <= DIST_OJOS_ABIERTOS) {
        dibujarOndasTimidas();
        tone(pinBuzzer, notasA[0], 30);
        delay(160);
        break;
      }

      dibujarOndasCompletas();

      if (intencion == 1)      idx = constrain(idx + random(0, 3), 0, totalEscalaA - 1);
      else if (intencion == 2) idx = constrain(idx - random(0, 3), 0, totalEscalaA - 1);
      else                     idx = constrain(idx + random(-3, 4), 0, totalEscalaA - 1);

      int duracion = (i == numSilabas - 1) ? random(200, 380) : random(80, 210);
      tone(pinBuzzer, notasA[idx], duracion);
      delay(duracion + random(30, 120));
    }
  }

  noTone(pinBuzzer);
  digitalWrite(pinLED, LOW);
  digitalWrite(pinTX_Voz, LOW);
}

void loop() {
  long cm = leerDistanciaCm();
  bool parHablando = (digitalRead(pinRX_Voz) == HIGH);

  if (parHablando) {
    parEstabaHablando = true;
    dibujarPuntosSuspensivos(cm);
    delay(180);
  } 
  else if (parEstabaHablando) {
    parEstabaHablando = false;
    emitirFraseA();
  } 
  else if (cm < DIST_OJOS_CERRADOS) {
    estabaDormido = true;
    mostrarEstadoQuieto(cm);
    delay(120);
  }
  else if (estabaDormido) {
    // Apenas retrocedes, vuelve a abrir los ojos y retoma la charla
    estabaDormido = false;
    emitirFraseA();
  }
  else {
    mostrarEstadoQuieto(cm);
    delay(120);
  }
}