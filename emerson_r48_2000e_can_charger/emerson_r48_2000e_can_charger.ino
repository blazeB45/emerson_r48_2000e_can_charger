/*
  Emerson R48-2000eR CAN controller (first stage: fixed voltage and current)
  Board:  ESP32-C3 SuperMini
  CAN:    MCP2515 module (8 MHz crystal), 125 kbit/s, library autowp/arduino-mcp2515
  Pins:   SCK 4, MISO 5 (through a divider from the 5 V module), MOSI 6, CS 7
  Frames: ID 0x0607FF83 (extended), data 03 F0 00 CMD + big-endian float
*/
#include <SPI.h>
#include <mcp2515.h>

MCP2515 mcp(7);

// Hardware settings and limits for a 16S LiFePO4 battery (314 Ah)
const float RATED_A = 47.0;       // Rated current of the R48-2000eR
const float TARGET_V = 56.8;     // Target voltage (3.55 V per cell on 16S) - set it to your battery's specification
const float TARGET_I = 20.0;     // Target current limit (20 A)

// Commands of the Emerson protocol
const uint8_t CMD_V_ONLINE  = 0x21;
const uint8_t CMD_I_ONLINE  = 0x22;
const uint8_t CMD_V_OFFLINE = 0x24;
const uint8_t CMD_I_OFFLINE = 0x19;

uint32_t lastTx = 0;
const uint32_t txInterval = 10000; // Send the online packets every 10 seconds

bool sendFloat(uint8_t cmd, float value) {
  union { float f; uint8_t b[4]; } u; 
  u.f = value;
  
  can_frame f;
  f.can_id  = 0x0607FF83 | CAN_EFF_FLAG;
  f.can_dlc = 8;
  
  f.data[0] = 0x03; 
  f.data[1] = 0xF0; // Unchanged (0xF0) for both voltage and current
  f.data[2] = 0x00; 
  f.data[3] = cmd;  // The command selects voltage/current and online/offline
  
  // Transmitted big-endian
  f.data[4] = u.b[3]; 
  f.data[5] = u.b[2]; 
  f.data[6] = u.b[1]; 
  f.data[7] = u.b[0];
  
  MCP2515::ERROR e = mcp.sendMessage(&f);
  if (e != MCP2515::ERROR_OK) { 
    Serial.printf("TX error, command 0x%02X: %d\n", cmd, (int)e); 
    return false; 
  }
  return true;
}

void sendOnlinePackets() {
  sendFloat(CMD_V_ONLINE, TARGET_V);
  delay(50); // Short pause so the CAN buffer can be processed
  sendFloat(CMD_I_ONLINE, TARGET_I / RATED_A);
}

void setup() {
  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 5000) delay(10);
  
  // SPI initialisation for the ESP32-C3 SuperMini (SCK, MISO, MOSI, CS)
  SPI.begin(4, 5, 6, 7);
  mcp.reset();
  mcp.setBitrate(CAN_125KBPS, MCP_8MHZ);
  mcp.setNormalMode();
  
  Serial.println("Started. Initial configuration...");

  // 1. Send the online values so the rectifier starts at the right values at once
  sendOnlinePackets();
  delay(200);

  // 2. Store the values in the rectifier's permanent (offline) memory.
  //    Note: this happens on every boot and wears its non-volatile memory.
  Serial.printf("Storing permanently in the rectifier: %.2f V and %.1f A\n", TARGET_V, TARGET_I);
  sendFloat(CMD_V_OFFLINE, TARGET_V);
  delay(100);
  sendFloat(CMD_I_OFFLINE, TARGET_I / RATED_A);
  
  lastTx = millis();
}

void loop() {
  // Cyclic resend of the online packets to keep control of the rectifier
  if (millis() - lastTx > txInterval) {
    lastTx = millis();
    sendOnlinePackets();
    Serial.printf("Keep-alive online packets sent (%.1f V, %.1f A).\n", TARGET_V, TARGET_I);
  }

  // Print the status frames received from the rectifier
  static uint32_t lastPrint = 0;
  can_frame rx;
  if (mcp.readMessage(&rx) == MCP2515::ERROR_OK && millis() - lastPrint > 5000) {
    lastPrint = millis();
    Serial.printf("RX Status: 0x%08lX -> ", (unsigned long)(rx.can_id & CAN_EFF_MASK));
    for (int k = 0; k < rx.can_dlc; k++) Serial.printf("%02X ", rx.data[k]);
    Serial.println();
  }
}
