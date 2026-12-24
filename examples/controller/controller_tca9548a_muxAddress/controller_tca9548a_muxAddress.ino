/* I2C controller muxAddress: Initalizes the mux pins and changes the target address 
 *  from default to custom.
 */

#include "controller_tca9548a.h"

const uint8_t DEFAULT_TARGET_ADDRESS = 0x70;
const uint8_t NEW_TARGET_ADDRESS = 0x71;

muxAddressPins tca9548a_muxPins = {4, 3, 2};

Controller_TCA9548A tca9548a(tca9548a_muxPins);


/* Stop program after transactions are done, reset device to perform transactions again */
void cleanup()
{
  while (1) {}
}

void setup()
{
  Serial.begin(9600);

  Wire.setWireTimeout(25000, true);

  uint8_t status = tca9548a.init();
  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    Serial.println(String("Init failed with status ") + status);
    cleanup();
  }
}

void scanAddresses()
{
  Serial.println("Scanning...");
  uint8_t count = 0;

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("Found 0x");
      Serial.println(addr, HEX);
      count++;
    }
  }

  Serial.print("Devices found: ");
  Serial.println(count);
}

void findAddress(uint8_t address)
{
  Wire.beginTransmission(address);
  bool found = (Wire.endTransmission() == 0);

  Serial.print("0x");
  Serial.print(address, HEX);
  Serial.println(found ? ": found" : ": no response");
}

void loop()
{
  
  /* Find default */
  Serial.println("Trying to find default target address.");
  findAddress(DEFAULT_TARGET_ADDRESS);

  uint8_t status = tca9548a.setAddress(NEW_TARGET_ADDRESS);
  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    Serial.println(String("Set Address failed with status ") + status);
    cleanup();
  }

  /* Validate the address changed */
  Serial.println("Changing target address to 0x71.");
  findAddress(NEW_TARGET_ADDRESS);

  /* Make sure the default address is not found */
  Serial.println("Making sure the default target address is not found.");
  findAddress(DEFAULT_TARGET_ADDRESS);

  status = tca9548a.deinit();
  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    Serial.println(String("Deinit failed with status ") + status);
  }

  Serial.println("Done");

  cleanup();
}
