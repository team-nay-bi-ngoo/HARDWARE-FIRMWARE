
#include <Arduino.h>
#include <string.h>

const unsigned int BUFFER_SIZE = 32;

char commandBuffer[BUFFER_SIZE];
unsigned int commandLength = 0;

// Xu ly lenh nhan duoc
void processCommand(const char *command) {

  if (strcmp(command, "OPEN") == 0) {

    Serial.println("ACK:OPEN");

  }
  else if (strcmp(command, "PING") == 0) {

    Serial.println("ACK:PONG");

  }
  else {

    Serial.print("ERR:UNKNOWN:");
    Serial.println(command);

  }
}

void setup() {

  Serial.begin(9600);

  // Bao hieu Arduino da khoi dong
  Serial.println("READY");

}

void loop() {

  while (Serial.available() > 0) {

    char incomingByte = Serial.read();

    // Bo qua ky tu CR
    if (incomingByte == '\r') {
      continue;
    }

    // Ky tu LF bao hieu ket thuc lenh
    if (incomingByte == '\n') {

      commandBuffer[commandLength] = '\0';

      if (commandLength > 0) {
        processCommand(commandBuffer);
      }

      commandLength = 0;

    }
    else {

      if (commandLength < BUFFER_SIZE - 1) {

        commandBuffer[commandLength++] = incomingByte;

      }
      else {

        commandLength = 0;
        Serial.println("ERR:TOO_LONG");

      }

    }

  }

}
