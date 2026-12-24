/* I2C peripheral: receives 1 byte from the controller and replies with
 * that value plus 20.
 */

#include <Wire.h>

const uint8_t MY_ADDRESS   = 0x08;   // must match the controller's PERIPHERAL_ADDRESS
const uint8_t REPLY_OFFSET = 20;

volatile uint8_t receivedValue = 0;
volatile bool    hasNewValue   = false;

/* Rx Callback */
void receiveEvent(int numBytes)
{
  while (Wire.available())
  {
    receivedValue = Wire.read();
    hasNewValue = true;
  }
}

/* Tx Callback */
void requestEvent()
{
  Wire.write(static_cast<uint8_t>(receivedValue + REPLY_OFFSET));
}

void setup()
{
  Serial.begin(9600);

  Wire.onReceive(receiveEvent);
  Wire.onRequest(requestEvent);
  Wire.begin(MY_ADDRESS);

  Serial.println("Peripheral ready");
}

void loop()
{
  if (hasNewValue)
  {
    hasNewValue = false;

    Serial.print("Peripheral received: ");
    Serial.println(receivedValue);
  }
}
