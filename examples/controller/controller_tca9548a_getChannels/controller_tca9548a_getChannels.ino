/* I2C controller getChannels: Retrieves the enabled channels from the TCA9548a.
 * Note: This example does not need a peripheral connected.
 */

#include <controller_tca9548a.h>

#define FEATURE_GET_CHANNELS_FROM_TCA

const uint8_t DEFAULT_TARGET_ADDRESS = 0x70;
const uint8_t NEW_TARGET_ADDRESS = 0x71;

Controller_TCA9548A tca9548a;


/* Stop program after transactions are done, reset device to perform transactions again */
void cleanup()
{
  while (1) {}
}

void setup()
{
  Serial.begin(9600);

  Wire.setWireTimeout(25000, true);

  delay(100);

  uint8_t status = tca9548a.init();
  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    Serial.println(String("Init failed with status ") + status);
    cleanup();
  }
}

void printEnabledChannels(uint8_t mask)
{
  Serial.print("Enabled channels:");

  if (mask == 0)
  {
    Serial.print(" none");
  }

  for (uint8_t ch = 0; ch < 8; ch++)
  {
    if (mask & (1 << ch))
    {
      Serial.print(' ');
      Serial.print(ch);
    }
  }
  Serial.println();
}

void loop()
{
  uint8_t tca_channels = 0;
  uint8_t status = tca9548a.enableChannel(CHANNEL6);
  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    Serial.println(String("Enable Channel failed with status ") + status);
  }
  
  status = tca9548a.getChannels(&tca_channels);
  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    Serial.println(String("Get Channel failed with status ") + status);
  }
  printEnabledChannels(tca_channels);

  status = tca9548a.enableChannel(CHANNEL5);
  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    Serial.println(String("Enable Channel failed with status ") + status);
  }
  
  status = tca9548a.getChannels(&tca_channels);
  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    Serial.println(String("Get Channel failed with status ") + status);
  }
  printEnabledChannels(tca_channels);

  status = tca9548a.deinit();
  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    Serial.println(String("Deinit failed with status ") + status);
  }

  Serial.println("Done");

  cleanup();
}
