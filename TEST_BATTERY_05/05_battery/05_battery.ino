//HAD LCODE GHIR TEST DIAL BATTERY WACH HOMA HADOOK O ILA KANO MZYANIN RAH KAYGOLHA F SERIAL MONITR O ILA KANO NA9SIN NFS LBLAAN
//NFS LPRINCIPE GHADE NDKHMO BIH BACH IKON 3NDHAN CALCUL DIAL BATTERIE AUSSI 7TA FL APPLICATION 






#define BATT_PIN       34 //HADA HOWA GPIO LPIN LI DRNAAH M3A  BATTERIE NICHAN BACH N7SBO VOLTAGE DIALHA
#define BATT_WARN_V    7.0f //ILA WSLAAT LA BATTERIE L 7V GHADE NDIRO WARNING F SERIAL MONITOR ET ALORS 7TAL FL APP LI DRNA
#define BATT_CUTOFF_V  6.6f //ILA WSL VOLTAGE 6.6V LI HOMA ANA L BATTERIE KHWAT , GHADE I7BESO LES SERVOS
#define BATT_ABSENT_V  3.0f //ILA KANT 3V KAY3NI RAH B7ALA MAKAYNA GA3 BATTERIE

float divider = 4.03f;     // 100k + 33k //HADA HOWA DIVISEUR DE TENSION LI 9ADINA B DEUX RESISTANCE EN SERIE  (100 +33)/33 = 4.03
float smooth = -1.0f;
//HADE LA VALEUR LI KAT9RA GPIO34 KAYKONO MABIN [0-3.3V] ,HADEK LA VALEUR LI KAT9TA KADRBHA B DIVIDER(4.03) O KAT3TINA VOLTAGE DIAL BATTERTIE DIAL ENTREE


float readPinVolts() { //HADE LA FONCTION KAT7SEB VOLTAGE LI KAY9RA L PIN LI KATKON MABIN [0-3.3V]
  // average 16 readings; analogReadMilliVolts uses the chip's factory calibration
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(BATT_PIN); //HAD LA FONCTION KAT7SEB L VOLTAGE EN mV 16 FOIS 
  return sum / 16.0f / 1000.0f; //HNA KAN9SMO 3LA 16 7IT 7SBAT 16 FOIS O KAT7SEM 3LA 1000 BACH T7WEL MN mV L V
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(30);
  delay(300);
  pinMode(BATT_PIN, INPUT); //HNA DRNAH INPUT 7IT BAGHYIN N9RAW LES VALEURS
  analogSetPinAttenuation(BATT_PIN, ADC_11db);
  Serial.println("=== TEST DIAL BATTERIE: ===   type: cal <multimeter volts>");
}

void loop() {
  if (Serial.available()) { //HADE KADIR TCHECK WACH KTBTI CHI 7AJA FL (SERIAL MONITOR)
    String cmd = Serial.readStringUntil('\n'); //HIYA LA VALEUR DIAL L BATTERIE LI KTBNA KATKON EN V
    cmd.trim(); //HADE KATDIR DELETE L DOK L SPACES O NEW LINES
    if (cmd.startsWith("cal ")) { //HNA KADIR CHECK WACH DAKCHI LI KTBTI KAYBDA B 'cal'
      float real = cmd.substring(4).toFloat(); //KAT7WL DOK NUMBER LI KTBRI F TEXT L FLOAT (NUMERICAL NUMBER)
      float pin = readPinVolts(); //HNA KAT9RA LA VALEUR DIAL VOLTAGE LI KAYNA F GPIO34
      if (real > 3.0f && pin > 0.3f) { //PUISQUE HAD PIN KAY9RA MABIN [0-3.3V] ILA KAN 9EL MN 0.3V C-A-D ASLAN LPIN MAWASLO WALO O ILA 9EL OU EGALE 3V RAH BATTERIE KHAWI ASLAN
        divider = real / pin;
        Serial.printf("\n>>> Put this in config.h:   #define BATT_DIVIDER      %.3ff\n\n", divider);
      } else {
        Serial.println("Calibration needs a battery connected (multimeter value above 3 V).");
      }
    }
  }

  static unsigned long last = 0;
  if (millis() - last < 500) return;
  last = millis();

  float pin = readPinVolts();
  float vb = pin * divider;  //HADE HIYA LI 3LIHA KOLCHI O KAT7SEB VALUER DIAL BATTERIE D'ENTREE
  smooth = (smooth < 0) ? vb : smooth + 0.2f * (vb - smooth);

  const char* st = smooth < BATT_ABSENT_V ? "NO BATTERY (USB only)" //HNA LI VALEUR DIAL ENTREE < 3V RAH MAKAYNCH BATTERIE
                 : smooth < BATT_CUTOFF_V ? "CUTOFF (servos would stop)" //HNA LI VALEUR DIAL ENTREE < 6V VOLTAGE 9LIL LES SERVO GHADE I7BSO
                 : smooth < BATT_WARN_V   ? "LOW (warning)" //HNA LI VALEUR DIAL ENTREE < 7V VOLTAGE HADA WARNING
                                          : "OK"; //HNA ILA KANT L3KS DIAL DAKCHI C-A-D >=7V C-A-D LES SERVO KHDMAIN MZYAAN
  Serial.printf("pin %.3f V | battery %.2f V | smoothed %.2f V | per cell %.2f V | %s\n",
                pin, vb, smooth, smooth / 2.0f, st); //O HNA GHADE ITL3O GA3 LES VALEURS F SERIAL MONTIRO
  if (pin > 3.0f) Serial.println("!!! pin above 3 V: check the divider resistors before going further"); 
  //HNA ILA KAN LPIN KAYPRA FOR 3V C-A-D TENSION LI KATSWL LIH KBIRA BZZAF,ALORS KAYN CHI MOCHKIL F DIVISUER
}
