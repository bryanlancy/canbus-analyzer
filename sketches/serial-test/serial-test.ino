#define MAX_OUTPUT 255

void setup()
{
  Serial.begin(115200);
  // Don't move on until serial connection is made
  while (!Serial) {}

  Serial.println(F("CAN init ok!"));
}

void loop() {

  static int j = 0;
  if(j < MAX_OUTPUT){
  for (int i = 0; i <= MAX_OUTPUT; i++) {
    Serial.print(j);
    Serial.print(" - ");
    Serial.println(j, BIN);
    j++;
    delay(100);
  }
  Serial.println("close");
  }
}
