
 // Commands (type then Enter):
//   h            show help
//   0 .. 7       select servo 0..7 (0 = next to the head)
//   + / -        selected servo pulse +10 us / -10 us 
//   ++ / --      selected servo pulse +50 us / -50 us
//   us 1450      set the selected servo pulse to 1450 us
//   wiggle       move the selected servo left/right around its center (find a channel)
//   sweep        slow sweep of the selected servo, -40 deg .. +40 deg
//   all          wiggle every servo one after the other, 0 -> 7 (check the order)
//   center       put every servo back to its center
//   print        print the CENTER_US table to copy into config.h

//LES COMMANDESL T9DER DIR:
// + / -    FACH GHADE TKHTAR SERVO LI BAGHE TCONTROLI [0-7] KADIR + /-  C-A-D KADOR LIMN/LIST B 10 us LI HIA 1.5 DEG
// + / -    FACH GHADE TKHTAR SERVO LI BAGHE TCONTROLI [0-9-7] KADIR + /-  C-A-D KADOR LIMN/LIST B 50 us LI HIA 7.5 DEG
// all : HADE KADIRHA ILA KNTI DAYR GA3 LES SERVO ALORS KAT7RKO MORA B3DYITAHOM B WA7D DELAY MACHI AU MEME TEMPS
// center : HAD L COMMAND KATKHLI KOLA SERVO KAYMCHI L CENTER DIALO LI NTA INITIALIZITH
// print : HAD L COMMAND KATKHLIK T3RF L CENTRAL PULSE DIAL SERVO
// sweep : HAD L COMMAND KATKHLI SERVO IDOR MABIN -40 deg / + 40 deg c-a-d limn o lisr
// =====================================================================================

#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

#define N_SERVOS        8
#define PCA_ADDR        0x40
#define SERVO_FREQ_HZ   50
#define I2C_SDA_PIN     21         
#define I2C_SCL_PIN     22        
#define PCA_OSC_HZ      27000000   // tune if pulses look off on a scope (25-27 MHz typical)

#define DEFAULT_CENTER  1400       // HNA 1400 7IT HIYA LI PULSATION LI DARO FL CODE L9DIM N9DRO NBDOLHA
#define US_PER_DEG      6.67f      // 1200 us over 180 deg, like the original code , BACH NT7RKO B 1 DEG HIA 6.67 PULSATION 
#define MIN_US          600 //PULSATION MINIMAL
#define MAX_US          2400 //PULSATION MAXIMAL

Adafruit_PWMServoDriver pca(PCA_ADDR);

int centerUs[N_SERVOS]; 
int selected = 0;

void writeUs(int servo, int us) {
  us = constrain(us, MIN_US, MAX_US);
  pca.writeMicroseconds(servo, us);
}

void centerAll() {
  for (int i = 0; i < N_SERVOS; i++) {
    writeUs(i, centerUs[i]);
    delay(80);                     // stagger the start so the battery is not hit all at once
  }
}

void moveSmooth(int servo, int fromUs, int toUs, int stepDelayMs) {
  int step = (toUs > fromUs) ? 5 : -5;
  for (int us = fromUs; (step > 0) ? us <= toUs : us >= toUs; us += step) {
    writeUs(servo, us);
    delay(stepDelayMs);
    yield();
  }
}

void wiggle(int servo) {
  int c = centerUs[servo];
  int d = (int)(25 * US_PER_DEG);  // +/- 25 deg
  moveSmooth(servo, c, c + d, 4);
  moveSmooth(servo, c + d, c - d, 4);
  moveSmooth(servo, c - d, c, 4);
}

void sweep(int servo) {
  int c = centerUs[servo];
  int d = (int)(40 * US_PER_DEG);  // +/- 40 deg
  moveSmooth(servo, c, c + d, 12);
  moveSmooth(servo, c + d, c - d, 12);
  moveSmooth(servo, c - d, c, 12);
}

void printTable() {
  Serial.println();
  Serial.println("// Paste this into config.h (and into tests 2 and 3):");
  Serial.print("const int CENTER_US[N_SERVOS] = {");
  for (int i = 0; i < N_SERVOS; i++) {
    Serial.print(centerUs[i]);
    if (i < N_SERVOS - 1) Serial.print(", ");
  }
  Serial.println("};");
  Serial.println();
}

void printHelp() {
  Serial.println();
  Serial.println("=== TEST 1: SERVO CHECK ===");
  Serial.println("0..7 select | + - ++ -- nudge | us <n> set | wiggle | sweep | all | center | print | h");
  Serial.print("Selected servo: "); Serial.print(selected);
  Serial.print("  pulse: "); Serial.print(centerUs[selected]); Serial.println(" us");
}

void showSelected() {
  Serial.print("Servo "); Serial.print(selected);
  Serial.print(" -> "); Serial.print(centerUs[selected]); Serial.println(" us");
}

void handleCommand(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd.length() == 1 && isDigit(cmd[0])) {
    int requested = cmd[0] - '0';
    if (requested < N_SERVOS) {
      selected = requested;
      showSelected();
      wiggle(selected);
    } else {
      Serial.println("Invalid servo: use 0..7");
    }
  } else if (cmd == "+")  { centerUs[selected] += 10; writeUs(selected, centerUs[selected]); showSelected(); }
  else if (cmd == "-")    { centerUs[selected] -= 10; writeUs(selected, centerUs[selected]); showSelected(); }
  else if (cmd == "++")   { centerUs[selected] += 50; writeUs(selected, centerUs[selected]); showSelected(); }
  else if (cmd == "--")   { centerUs[selected] -= 50; writeUs(selected, centerUs[selected]); showSelected(); }
  else if (cmd.startsWith("us ")) {
    centerUs[selected] = constrain(cmd.substring(3).toInt(), MIN_US, MAX_US);
    writeUs(selected, centerUs[selected]);
    showSelected();
  }
  else if (cmd == "wiggle") { wiggle(selected); }
  else if (cmd == "sweep")  { sweep(selected); }
  else if (cmd == "all") {
    for (int i = 0; i < N_SERVOS; i++) {
      Serial.print("Wiggling servo "); Serial.println(i);
      wiggle(i);
      delay(300);
    }
  }
  else if (cmd == "center") { centerAll(); Serial.println("All servos centered."); }
  else if (cmd == "print")  { printTable(); }
  else if (cmd == "h")      { printHelp(); }
  else { Serial.print("Unknown command: "); Serial.println(cmd); }
}

void setup() {
  Serial.begin(115200);
  delay(300);

  for (int i = 0; i < N_SERVOS; i++) centerUs[i] = DEFAULT_CENTER;

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  pca.begin();
  pca.setOscillatorFrequency(PCA_OSC_HZ);
  pca.setPWMFreq(SERVO_FREQ_HZ);
  delay(10);

  centerAll();
  printHelp();
}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    handleCommand(line);
  }
}
