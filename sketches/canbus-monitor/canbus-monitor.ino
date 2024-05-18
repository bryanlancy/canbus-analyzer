#include <SPI.h>
#include "mcp2515_can.h"
#include "canbus-parser.hpp"

#define MAX_DATA_SIZE 8
const int SPI_CS_PIN = 9;
const int CAN_INT_PIN = 2;

mcp2515_can CAN(SPI_CS_PIN);  // Set CS pin

Canbus_Analyzer canbus_analyzer("CAN init ok!", "9999999999");

void setup() {
  Serial.begin(115200);
  // Don't move on until serial connection is made
  while (!Serial) {
  }

  // init can bus : baudrate = 500k
  while (CAN_OK != CAN.begin(CAN_500KBPS)) {
    Serial.println(F("CAN init err"));
    delay(100);
  }
  canbus_analyzer.print_init_message();
}

// to receive frame fastly, a poll in loop() is required.

uint32_t id;
uint8_t type;  // bit0: ext, bit1: rtr
uint8_t len;
byte cdata[MAX_DATA_SIZE] = { 0 };

void loop() {
  // check if data coming
  if (CAN_MSGAVAIL != CAN.checkReceive()) {
    return;
  }

  char prbuf[32 + MAX_DATA_SIZE * 3];
  int i, n;

  unsigned long t = millis();
  // read data, len: data length, buf: data buf
  CAN.readMsgBuf(&len, cdata);

  id = CAN.getCanId();
  type = (CAN.isExtendedFrame() << 0) | (CAN.isRemoteRequest() << 1);
  /*
     * MCP2515(or this driver) could not handle properly
     * the data carried by remote frame
     */

  n = sprintf(prbuf, "%04lu.%03d ", t / 1000, int(t % 1000));
  /* Displayed type:
     *
     * 0x00: standard data frame
     * 0x02: extended data frame
     * 0x30: standard remote frame
     * 0x32: extended remote frame
     */
  static const byte type2[] = { 0x00, 0x02, 0x30, 0x32 };
  n += sprintf(prbuf + n, "RX: [%08lX](%02X) ", (unsigned long)id, type2[type]);


  for (i = 0; i < len; i++) {
    n += sprintf(prbuf + n, "%02X ", cdata[i]);
  }
  canbus_analyzer.print_to_serial(prbuf);
}
// END FILE
