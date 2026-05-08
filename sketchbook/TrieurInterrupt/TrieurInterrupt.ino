#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();

// === PINS TCS3200 ===
#define S0 4
#define S1 5
#define S2 6
#define S3 7
#define OUT 2

// === SERVO PCA9685 ===
#define SERVO_TRIEUR 0
#define SERVO_TIROIR 1
#define SERVO_MIN 120
#define SERVO_MAX 560


// Positions
#define POS_OBSCURITE 110
#define POS_LUMIERE   125

#define POS_ATTENTE     65
#define POS_CAPTEUR     126
#define POS_EJECTION    160
#define POS_DARK  110

// === VARIABLES ===
volatile unsigned long pulseCount = 0;

float darkR, darkG, darkB;
float lightR, lightG, lightB;

bool modeAuto = false;

// === MACHINE D'ETAT ===
enum State {
  SERVO_OBSCURITE,
  LECTURE_OBSCURITE,
  SERVO_LUMIERE,
  LECTURE_LUMIERE,
  AFFICHAGE_VALEURS
};

State currentState = SERVO_OBSCURITE;
unsigned long stateStartTime = 0;


enum ColorType {
    INCONNU = 0,
    ORANGE,
    JAUNE,
    BLANC,
    VERT,
    MARRON
};

int anglePourCouleur(ColorType couleur) {
  switch (couleur) {
    case VERT: return 25;
    case ORANGE: return 75;
    case BLANC: return 90;   // à ajuster si besoin
    case JAUNE: return 125;
    case MARRON: return 150;
    case INCONNU: return 0;
    default: return 0;
  }
}

ColorType detectColor(float R, float G, float B);

const char* colorToString(ColorType c) {
    switch (c) {
        case ORANGE: return "ORANGE";
        case JAUNE: return "JAUNE";
        case BLANC: return "BLANC";
        case VERT: return "VERT";
        case MARRON: return "MARRON";
        default: return "INCONNU";
    }
}

ColorType charToColor(char c) {
    switch (c) {
        case 'V': return VERT;
        case 'O': return ORANGE;
        case 'B': return BLANC;
        case 'J': return JAUNE;
        case 'M': return MARRON;
        default: return INCONNU;
    }
}

struct ColorRef {
    float r, g, b;
    ColorType color;
};

ColorRef refs[] = {
    {49, 62, 48, ORANGE},
    {33, 31, 23, ORANGE},
    {30, 41, 25, ORANGE},
    {58, 96, 65, ORANGE},
    {519.00, 114.00, 94.00, ORANGE},
    {46, 84, 39, JAUNE},
    {61, 133, 80, JAUNE},
    {580.00, 400.00, 193.00, JAUNE},
    {222.00, 114.00, 95.00, ORANGE},
    {15, 21, 15, BLANC},
    {34, 72, 41, BLANC},
    {30, 58, 29, BLANC},
    {19, 44, 25, VERT},
    {22, 48, 32, VERT},
    {200.00, 140.00, 113.00, VERT},
    {15, 20, 12, MARRON},
    {13, 19, 15, MARRON},
    {25, 44, 27, MARRON}
};

ColorType detectColor(float R, float G, float B) {
    float bestDist = 1e9;
    ColorType bestColor = INCONNU;

    for (int i = 0; i < sizeof(refs)/sizeof(refs[0]); i++) {
        float d = distance(R, G, B, refs[i].r, refs[i].g, refs[i].b);

        if (d < bestDist) {
            bestDist = d;
            bestColor = refs[i].color;
        }
    }

    if (bestDist > 500) return INCONNU;

    return bestColor;
}

float distance(float r1, float g1, float b1, float r2, float g2, float b2) {
    return sqrt(
        (r1 - r2)*(r1 - r2) +
        (g1 - g2)*(g1 - g2) +
        (b1 - b2)*(b1 - b2)
    );
}

// === INTERRUPTION ===
void countPulse() {
  pulseCount++;
}

// === SERVOS ===

// deplacement languette
void allerA(int angle) {
  angle = constrain(angle, 0, 180);
  int pulse = map(angle, 0, 180, SERVO_MIN, SERVO_MAX);
  pwm.setPWM(SERVO_TIROIR, 0, pulse);
}

// deplacement trieur
void trierDans(int angle) {
  angle = constrain(angle, 0, 180);
  int pulse = map(angle, 0, 180, SERVO_MIN, SERVO_MAX);
  pwm.setPWM(SERVO_TRIEUR, 0, pulse);
}


// === LECTURE CAPTEUR ===
unsigned long readColor(int s2, int s3) {
    digitalWrite(S2, s2);
    digitalWrite(S3, s3);
    delayMicroseconds(2000);

    pulseCount = 0;

    unsigned long start = millis();
    while (millis() - start < 150) {}

    return pulseCount;
}

void readRGB(float &r, float &g, float &b) {
  r = readColor(LOW, LOW);
  g = readColor(HIGH, HIGH);
  b = readColor(LOW, HIGH);
}


// === NORMALISATION ===
void normalize(float r, float g, float b, float &nr, float &ng, float &nb) {
  nr = (r - darkR) / (lightR - darkR);
  ng = (g - darkG) / (lightG - darkG);
  nb = (b - darkB) / (lightB - darkB);

  // clamp
  nr = constrain(nr, 0, 1);
  ng = constrain(ng, 0, 1);
  nb = constrain(nb, 0, 1);
}

// === SETUP ===
void setup() {
    Serial.begin(115200);

    // TCS3200
    pinMode(S0, OUTPUT);
    pinMode(S1, OUTPUT);
    pinMode(S2, OUTPUT);
    pinMode(S3, OUTPUT);
    pinMode(OUT, INPUT);

    digitalWrite(S0, HIGH);
    digitalWrite(S1, HIGH); // 100%
    // digitalWrite(S1, LOW);  // 20%

    attachInterrupt(digitalPinToInterrupt(OUT), countPulse, RISING);

    // PCA9685
    pwm.begin();
    pwm.setPWMFreq(50);
    delay(10);

    Serial.println("=== DEMARRAGE ===");
    displayhelp();
    trierDans(0);
    delay(500);

    stateStartTime = millis();
}





// === LOOP ===
void loop() {
  handleSerial();

  if (modeAuto) {
    runStateMachine();
  }
}




void runStateMachine() {

  switch (currentState) {

    case SERVO_OBSCURITE:
      Serial.println("-> SERVO_OBSCURITE");
      allerA(POS_OBSCURITE);
      stateStartTime = millis();
      currentState = LECTURE_OBSCURITE;
      break;

    case LECTURE_OBSCURITE:
      if (millis() - stateStartTime > 800) {
        readRGB(darkR, darkG, darkB);

        Serial.print("Dark: ");
        Serial.print(darkR); Serial.print(" ");
        Serial.print(darkG); Serial.print(" ");
        Serial.println(darkB);

        currentState = SERVO_LUMIERE;
      }
      break;

    case SERVO_LUMIERE:
      Serial.println("-> SERVO_LUMIERE");
      allerA(POS_LUMIERE);
      stateStartTime = millis();
      currentState = LECTURE_LUMIERE;
      break;

    case LECTURE_LUMIERE:
      if (millis() - stateStartTime > 800) {
        readRGB(lightR, lightG, lightB);

        Serial.print("Light: ");
        Serial.print(lightR); Serial.print(" ");
        Serial.print(lightG); Serial.print(" ");
        Serial.println(lightB);

        currentState = AFFICHAGE_VALEURS;
      }
      break;

    case AFFICHAGE_VALEURS:

      Serial.println("=== RESULTATS ===");

      Serial.print("Dark  : ");
      Serial.print(darkR); Serial.print(" ");
      Serial.print(darkG); Serial.print(" ");
      Serial.println(darkB);

      Serial.print("Light : ");
      Serial.print(lightR); Serial.print(" ");
      Serial.print(lightG); Serial.print(" ");
      Serial.println(lightB);

      Serial.println("================");

      delay(1000);

      currentState = SERVO_OBSCURITE;
      break;
  }
}
void displayhelp() {
    Serial.println("0 - position obscurité");
    Serial.println("1 - position lumière");
    Serial.println("2 - position attente");
    Serial.println("3 - position capteur");
    Serial.println("4 - position ejection");
    Serial.println("r - lecture capteur");
    Serial.println("p - affichage valeurs");
    Serial.println("d - calibration obscurité");
    Serial.println("l - calibration lumière");
    Serial.println("a - mode auto");
    Serial.println("m - mode manuel");
    Serial.println("h - help");
}

void handleSerial() {
  if (Serial.available()) {
    char cmd = Serial.read();
    Serial.print("Serie:");Serial.println(cmd);

    switch (cmd) {
        case '0':
            Serial.println("Servo -> obscurité");
            allerA(POS_OBSCURITE);
            break;

        case 'h':
            displayhelp();
            break;

        case '1':
            Serial.println("Servo -> lumière");
            allerA(POS_LUMIERE);
            break;

        case '2':
            Serial.println("Servo -> attente");
            allerA(POS_ATTENTE);
            break;

        case '3':
            Serial.println("Servo -> capteur");
            allerA(POS_CAPTEUR);
            break;

        case '4':
            Serial.println("Servo -> ejection");
            allerA(POS_EJECTION);
            break;


        case 'p':
            Serial.println("=== VALEURS ===");

            Serial.print("Dark  : ");
            Serial.print(darkR); Serial.print(" ");
            Serial.print(darkG); Serial.print(" ");
            Serial.println(darkB);

            Serial.print("Light : ");
            Serial.print(lightR); Serial.print(" ");
            Serial.print(lightG); Serial.print(" ");
            Serial.println(lightB);
        break;

        case 'd':
            Serial.println("Calibration obscurité");
            readRGB(darkR, darkG, darkB);
        break;

        case 'l':{
            Serial.println("Calibration lumière");
            readRGB(lightR, lightG, lightB);
            break;
          }
        case 'a':{
            Serial.println("Mode AUTO");
            modeAuto = true;
            currentState = SERVO_OBSCURITE;
            break;
          }

        case 'm':{
            Serial.println("Mode MANUEL");
            modeAuto = false;
            break;
          }

        case 'r': {
            Serial.println("Lecture capteur...");
            float r, g, b;
            float nr, ng, nb;
            readRGB(r, g, b);

            Serial.print(r); Serial.print(" ");
            Serial.print(g); Serial.print(" ");
            Serial.println(b);

            ColorType color = detectColor(r, g, b);
            Serial.print("color type: "); Serial.println(color);

            int angle = anglePourCouleur(color);
            Serial.print("angle: "); Serial.println(angle);


            Serial.print("Couleur: ");
            Serial.println(colorToString(color));

            trierDans(angle);

            // {58, 96, 65, ORANGE},
            Serial.print("{"); Serial.print(r); Serial.print(", ");
            Serial.print(g); Serial.print(", ");
            Serial.print(b); Serial.print(", COULEUR},");
        break;
        }


        case 'V':
        case 'O':
        case 'J':
        case 'M':
        case 'B': {
            ColorType c = charToColor(cmd);
            int angle = anglePourCouleur(c);
            Serial.print("Angle: "); Serial.println(angle);

            trierDans(angle);
            break;
        }

    }
  }
}