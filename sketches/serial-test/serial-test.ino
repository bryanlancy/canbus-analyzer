#include "canbus-parser.hpp"

#define MAX_OUTPUT 255
#define START_DELAY_MS 1000
#define LOOP_DELAY_MS 1000
#define CANCEL_REPEAT 10

void addLeadingToBin(String &num_in_binary, unsigned int n, int length = 8)
{
  for (byte i = sizeof(n) * 8 - 1; i--;)
  {
    if (i == 0)
    {
      num_in_binary.concat(bitRead(n, i));
      break;
    }
    else if (i < length)
    {
      num_in_binary.concat(bitRead(n, i));
    }
  }
}

Canbus_Analyzer canbus_analyzer("CAN init ok!", "9999999999");

void setup()
{
  Serial.begin(115200);
  // Don't move on until serial connection is made
  while (!Serial)
  {
  }

  canbus_analyzer.print_init_message();
  // Delay to allow connection to be properly made
  delay(START_DELAY_MS);
}

void loop()
{
  static int j = 0;
  static int cancel_sent_count = 0;

  if (j < MAX_OUTPUT)
  {
    for (int i = 0; i <= MAX_OUTPUT; i++)
    {
      String number10 = ""; // Number represented in base 10
      String number2 = "";  // Number represented in binary

      // Add leading 0s to base 10, max is 255 so all should be 3 characters
      if (j < 100)
        number10.concat(0);
      if (j < 10)
        number10.concat(0);
      number10.concat(j);

      // Add leading 0s to binary, max is 255 so all should be 7 characters
      addLeadingToBin(number2, j, 7);
      canbus_analyzer.print_to_serial(number10 + "-" + number2);

      j++;
      // delay(LOOP_DELAY_MS);
    }
  }
  else if (cancel_sent_count < CANCEL_REPEAT)
  {
    canbus_analyzer.print_close_message();
    // delay(LOOP_DELAY_MS);
    cancel_sent_count++;
  }
}
