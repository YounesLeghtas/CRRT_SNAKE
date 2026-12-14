

//HAD L CODE GHADE NKHDMO BIH FACH GHADE IKML ROBOT O EXATEMENT BACH NDRO TEST DIAL TURNING(LEFT/RIGHT) O BACKWARD 7IT DEJA DRNA TEST L FORWARD
// O KAN9DRO NT7KMO FL MOVEMENT DIAL ROBOT F SERIAL MONITOR O MACHI LWIFI 7IT ASLAN RAH GHIR TEST DAKCHI 3LACH WLKN N9DRO NZIDO L WIFI AUSSI

// COMMANDS HOMA:
//  w  forward        
//  s  backward        
//  x  stop (robot kayrj3 droite)
//  1 / 2 / 3         speed slow / medium / fast  //HADE KAT7KEM FL FREQUENCE PUISQUE HIA LI KAT7KM FL LA VITESSE DIAL PROPAGATION DIAL ONDE 1=0.4 HZ / 2=0.8 HZ / 3=1.3 HZ
//  a  turn left 5 deg   O ILA B9ITI KAT SPAMI a a a C-A-D KATZID TDOR B 5 deg KOLA MRA
//  d  turn right 5 deg  O ILA B9ITI KAT SPAMI d d d C-A-D KATZID TDOR B 5 deg KOLA MRA
//  c  kadir droite
//  amp 40    INTERVALLE HOWA [10-60] B7AL TEST 2
//  waves 1.0   INTERVALLE HOWA [0.5-2.0] B7AL TEST 2
//  turnmax 20   HADW WA7D L COMMAND KANTKBOHA BACH NDIRO LIMIT L NOMBRE DIAL LES DEGRE BACH I9DR IDOR ROBOT


//LFAR9 MABIN HAD L TEST3 O TEST2 HOWA HADA ZAYD FIH TMCHI LOR O DOR 3LA LIMN O LISR


#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

#define N_SERVOS        8
#define PCA_ADDR        0x40
#define SERVO_FREQ_HZ   50
#define I2C_SDA_PIN     21         
#define I2C_SCL_PIN     22         
#define PCA_OSC_HZ      27000000
#define US_PER_DEG      6.67f
#define MIN_US          600
#define MAX_US          2400
#define JOINT_LIMIT_DEG 70.0f

#define TICK_MS         20
#define AMP_RATE        40.0f      // deg/s
#define FREQ_RATE       1.0f       // Hz/s  (a full reverse at 1 Hz takes about 2 s)
#define TURN_RATE       30.0f      // deg/s

#define REVERSE_WAVE    false // ILA w COMMAND KHLAT ROBOT IRJ3 LOR MACHI L9DAM KHASNA NRDO HAD VARIABLE True 
#define INVERT_TURN     false // ILA a COMMAND KHLAT L ROBOT IMCHI LIMN MACHI LISR KHASNA NDBLO HAD VARIABLE L True

const int CENTER_US[N_SERVOS] = {1400, 1400, 1400, 1400, 1400, 1400, 1400, 1400};

Adafruit_PWMServoDriver pca(PCA_ADDR);

// settings
float setAmp = 40.0f, setWaves = 1.0f, turnMax = 20.0f;
const float SPEEDS[3] = {0.4f, 0.8f, 1.3f};   // Hz
float speedHz = SPEEDS[1];

// commands
int   dir = 0;          // +1 forward, -1 backward, 0 stopped
float turnCmd = 0.0f;   // degrees, + = right

// live state
float phase = 0.0f, curAmp = 0.0f, curFreq = 0.0f, curTurn = 0.0f;
unsigned long lastTick = 0, lastPrint = 0;

float approach(float cur, float target, float maxStep) {
  if (target > cur) return min(cur + maxStep, target);
  return max(cur - maxStep, target);
}

void writeJoint(int i, float deg) {  //HAD LA FONCTION 7TA HIYA MOHIMA BZZF 7IT HIA LI KATWEL ANGLES L DES PULSATION
  deg = constrain(deg, -JOINT_LIMIT_DEG, JOINT_LIMIT_DEG);
  int us = CENTER_US[i] + (int)(deg * US_PER_DEG);
  pca.writeMicroseconds(i, constrain(us, MIN_US, MAX_US)); //HADE HIYA BUILT-IN FUNCTION LI KAN3TIW BIHA LES VALEURS L SERVO DIALNA 
  }
}

void tick(float dt) { //HADE L FONTION PRINCIPALE LI KAT7KEM F LES ARTICULATION DIAL ROBOT
  bool moving = (dir != 0);
  float tgtFreq = moving ? dir * speedHz : 0.0f;
  float tgtTurn = moving ? turnCmd : 0.0f;
  float tgtAmp  = moving ? setAmp : 0.0f;
  if (tgtAmp + fabs(tgtTurn) > JOINT_LIMIT_DEG) tgtAmp = JOINT_LIMIT_DEG - fabs(tgtTurn);

  curAmp  = approach(curAmp,  tgtAmp,  AMP_RATE  * dt);
  curFreq = approach(curFreq, tgtFreq, FREQ_RATE * dt);
  curTurn = approach(curTurn, tgtTurn, TURN_RATE * dt);

  phase += TWO_PI * curFreq * dt * (REVERSE_WAVE ? -1 : 1);
  if (phase > TWO_PI) phase -= TWO_PI;
  if (phase < 0)      phase += TWO_PI;

  float bend = INVERT_TURN ? -curTurn : curTurn;
  for (int i = 0; i < N_SERVOS; i++) { // HAD LA PARTIE HIA LI 3LIHA KOLCHI O FIHA KAYT7SBO LES ANGLES DIAL LES ARTICULATION
    float k = TWO_PI * setWaves * i / (N_SERVOS - 1);
    writeJoint(i, curAmp * sin(phase + k) + bend);
  }
}

void printState() {
  Serial.print(dir > 0 ? "FORWARD" : dir < 0 ? "BACKWARD" : "STOPPED");
  Serial.print(" | speed "); Serial.print(speedHz);
  Serial.print(" Hz | turn "); Serial.print(turnCmd);
  Serial.print(" | amp "); Serial.print(setAmp);
  Serial.print(" | waves "); Serial.print(setWaves);
  Serial.print(" | turnmax "); Serial.println(turnMax);
}

void handleCommand(String cmd) {
  cmd.trim();
  if (cmd == "w") dir = 1;
  else if (cmd == "s") dir = -1;
  else if (cmd == "x") { dir = 0; turnCmd = 0; }
  else if (cmd == "a") turnCmd = max(turnCmd - 5.0f, -turnMax);
  else if (cmd == "d") turnCmd = min(turnCmd + 5.0f,  turnMax);
  else if (cmd == "c") turnCmd = 0;
  else if (cmd == "1" || cmd == "2" || cmd == "3") speedHz = SPEEDS[cmd[0] - '1'];
  else if (cmd.startsWith("amp "))     setAmp   = constrain(cmd.substring(4).toFloat(), 10.0f, 60.0f);
  else if (cmd.startsWith("waves "))   setWaves = constrain(cmd.substring(6).toFloat(), 0.5f, 2.0f);
  else if (cmd.startsWith("turnmax ")) turnMax  = constrain(cmd.substring(8).toFloat(), 0.0f, 35.0f);
  else if (cmd != "print" && cmd.length()) {
    Serial.println("Keys: w s x | a d c | 1 2 3 | amp <n> | waves <n> | turnmax <n> | print");
    return;
  }
  if (cmd.length()) printState();
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(30);
  delay(300);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  pca.begin();
  pca.setOscillatorFrequency(PCA_OSC_HZ);
  pca.setPWMFreq(SERVO_FREQ_HZ);
  for (int i = 0; i < N_SERVOS; i++) { writeJoint(i, 0); delay(80); }
  Serial.println("=== TEST 3: STEERING AND REVERSE === w/s/x drive, a/d/c steer, 1/2/3 speed");
  lastTick = millis();
}

void loop() {
  if (Serial.available()) handleCommand(Serial.readStringUntil('\n'));

  unsigned long now = millis();
  if (now - lastTick >= TICK_MS) {
    float dt = (now - lastTick) / 1000.0f;
    lastTick = now;
    tick(dt);
  }
}
