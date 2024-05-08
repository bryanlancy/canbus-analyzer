#define MAX_OUTPUT 255

void printBinWithLeading(Print &out, unsigned int n) {
  for (byte i = sizeof(n) * 8 - 1; i--;) {
    if (i < 8) {
      out.print(bitRead(n, i));
    }
    // out.println(sizeof(n) * 8 - 1);

    if (i == 0) {
      break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  // Don't move on until serial connection is made
  while (!Serial) {}

  Serial.println(F("CAN init ok!"));
}

void loop() {
  static byte val = 16;
  static int j = 0;
  if (j < MAX_OUTPUT) {
    for (int i = 0; i <= MAX_OUTPUT; i++) {
      if (j < 100) Serial.print('0');
      if (j < 10) Serial.print('0');
      Serial.print(j);
      // Serial.println(j, BIN);
      j++;

      printBinWithLeading(Serial, j);


      Serial.println();
      delay(100);
    }
    Serial.println("close");
  } else {
    Serial.println("close");
  }
}
