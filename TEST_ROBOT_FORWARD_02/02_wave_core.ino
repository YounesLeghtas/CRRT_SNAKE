
//HADOK LES VALEURS LI L9INA F TEST 01 GHADE NDIROHOM HNA F CENTRE_US BACH N9DRO N CONTROLLIW LES SERVO F WA7D PRECISION TAL3A


//HAD LCODE KAYDIR WA7D TEST L ROBOT FACH GHADE IKML WACH KAY9DR IDIR WA7D NORMAL FORWARD UNDULATION MOVE BLA WIFI BLA WALO
//HAD CODE GHADE NKHDMO BIH FACH GHADE IKMLO TRKAB DIAL ROBOT 
//KAN9DRO N CONTROLLIW ROBOT F SERIAL MONITOR ,7IT HNA MAKAYNACH L OPTION DIAL L WIFI LI N9DRO NZIDOHA DONC GHADE N7TAJO CABLE USB TWIL
// COMMMANDS HOMA:
// go          KADIR START L WAVE O ROBOT KAYBDA IT7REK
// stop        KADIR STOP 3ADE O ROBOT MAKAY7BSCH F POSITION O HOWA ONDULEE KAYRJ3 DROITE 7IT ILA B9A ONDULE GHADE ITL3 AMPERAGE LI KAYJBED
// amp 40      KANDIRO FIX L AMPLITUDE F 40 deg O INTERVALLE HOWA [10-60] ILA KTBTI amp 100 KATWLI amp 60 , T9DR TBDEL AMPLITUDE O ROBOT KAYT7REK
// waves 1.0   INTERVALL HOWA [0.5 - 2.0] HADE KAT7KM FL LA PHASE MABIN KOLA SERVO C-A-D FACH IT7REK SERVO 1 IMTA GHADE IT7RK SERVO 2 WACH MORA 1SECOND WAL MORA 0.5 SECOND ... 
// freq 0.8    INTERVALLE HOWA [0.1 - 2.5] BL HZ O HIA LI KAT7KM FL LA VITESSE DE PROPAGATION DIAL ONDE (FREQUENCE D'ONDE)
// print       HAD COMMAND KAT3TIK GA3 LES DONNES ACTUEL DIAL ROBOT C-A-D AMPLITUDE,FREQUENCE,WACH KAYT7REK WLA LA ETC ..
// =====================================================================================

#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

#define N_SERVOS        8
#define PCA_ADDR        0x40 //HADE ADRESS DIAL PCA
#define SERVO_FREQ_HZ   50 // HADE FREQUENCE LI GHADE N CONTROLIH BIHA SERVO
#define I2C_SDA_PIN     21        
#define I2C_SCL_PIN     22         
#define PCA_OSC_HZ      27000000
#define US_PER_DEG      6.67f
#define MIN_US          600 //PULSATION MINIMAL
#define MAX_US          2400 //PULSATION MAXIMAL 
#define JOINT_LIMIT_DEG 70.0f      // HNA DRNA DEG LIMIT HOWA +/- 70 DEGREE 

#define TICK_MS         20         // 50 Hz control loop
#define AMP_RATE        40.0f      // deg per second (how fast amplitude may change)
#define FREQ_RATE       1.0f       // Hz per second


//HNA GHADE NDIRO RESULT DIAL TEST LWL 7IT KOLA SERVO O CENTER PULSATION DIALO
const int CENTER_US[N_SERVOS] = {1400, 1400, 1400, 1400, 1400, 1400, 1400, 1400};

Adafruit_PWMServoDriver pca(PCA_ADDR);

// settings
float setAmp = 40.0f, setWaves = 1.0f, setFreq = 0.8f; //HNA LES VALEURS DIAL L FUNCTION SINUSOIDALE LI GHADE T7RK ROBOT
bool running = false; //HADA VARIABLE DIALW WACH ROBOT EN MOVEMENT OU NON

// live state (eased toward the targets)
float phase = 0.0f, curAmp = 0.0f, curFreq = 0.0f;
unsigned long lastTick = 0;

float approach(float cur, float target, float maxStep) {
  if (target > cur) return min(cur + maxStep, target);
  return max(cur - maxStep, target);
}

void writeJoint(int i, float deg) {  //HAD LA FONCTION 7TA HIYA MOHIMA BZZF 7IT HIA LI KATWEL ANGLES L DES PULSATION
  deg = constrain(deg, -JOINT_LIMIT_DEG, JOINT_LIMIT_DEG);
  int us = CENTER_US[i] + (int)(deg * US_PER_DEG);
  pca.writeMicroseconds(i, constrain(us, MIN_US, MAX_US)); //HADE HIYA BUILT-IN FUNCTION LI KAN3TIW BIHA LES VALEURS L SERVO DIALNA 
}

void tick(float dt) { //HADE L FONTION PRINCIPALE LI KAT7KEM F LES ARTICULATION DIAL ROBOT
  float tgtAmp  = running ? setAmp  : 0.0f; //HNA KAT9RA LES VALEURS DIAL AMPLITUDE LI KAN3TIWHA F SERIAL MONITOR
  float tgtFreq = running ? setFreq : 0.0f; //HNA KAT9RA LES VALEURS DIAL FREQUENCE LI KAN3TIWHA F SERIAL MONITOR
  curAmp  = approach(curAmp,  tgtAmp,  AMP_RATE  * dt);
  curFreq = approach(curFreq, tgtFreq, FREQ_RATE * dt);

  phase += TWO_PI * curFreq * dt;
  if (phase > TWO_PI) phase -= TWO_PI;   // sin() is periodic, so this never causes a jump

  for (int i = 0; i < N_SERVOS; i++) { // HAD LA PARTIE HIA LI 3LIHA KOLCHI O FIHA KAYT7SBO LES ANGLES DIAL LES ARTICULATION
    float k = TWO_PI * setWaves * i / (N_SERVOS - 1);
    writeJoint(i, curAmp * sin(phase + k));
  }
}

void printState() {
  Serial.print(running ? "RUNNING" : "STOPPED");
  Serial.print(" | amp "); Serial.print(setAmp);
  Serial.print(" | waves "); Serial.print(setWaves);
  Serial.print(" | freq "); Serial.print(setFreq);
  Serial.print(" Hz | now amp "); Serial.print(curAmp);
  Serial.print(" freq "); Serial.println(curFreq);
}

void handleCommand(String cmd) {
  cmd.trim();
  if (cmd == "go")        { running = true;  Serial.println("GO"); }
  else if (cmd == "stop") { running = false; Serial.println("STOP"); }
  else if (cmd.startsWith("amp "))   { setAmp   = constrain(cmd.substring(4).toFloat(), 10.0f, 60.0f); printState(); }
  else if (cmd.startsWith("waves ")) { setWaves = constrain(cmd.substring(6).toFloat(), 0.5f, 2.0f);  printState(); }
  else if (cmd.startsWith("freq "))  { setFreq  = constrain(cmd.substring(5).toFloat(), 0.1f, 2.5f);  printState(); }
  else if (cmd == "print") { printState(); }
  else if (cmd.length())   { Serial.println("Commands: go | stop | amp <n> | waves <n> | freq <n> | print"); }
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(30);     // never let a missing newline stall the wave
  delay(300);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  pca.begin();
  pca.setOscillatorFrequency(PCA_OSC_HZ);
  pca.setPWMFreq(SERVO_FREQ_HZ);
  for (int i = 0; i < N_SERVOS; i++) { writeJoint(i, 0); delay(80); }
  Serial.println("=== TEST 2: WAVE CORE === type 'go' to start");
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
