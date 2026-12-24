/* I2C controller: sends 5 transactions to a peripheral through a TCA9548A,
 * then closes the channel and stops. The peripheral will add 20 to the data recieved
 * as the response.
 * Note: This example needs a peripheral connected to channel 6.
 */

#include "controller_tca9548a.h"

const uint8_t PERIPHERAL_CHANNEL = CHANNEL6;
const uint8_t PERIPHERAL_ADDRESS = 0x08;
const uint8_t NUM_TRANSACTIONS   = 5;

Controller_TCA9548A tca9548a;
i2c_transaction transaction = {};

/* Send i2c transactions */
void sendTransactions()
{
  for (uint8_t i = 0; i < NUM_TRANSACTIONS; i++)
  {
    uint8_t value = i + 1;
    uint8_t reply = 0;
    
    transaction.tx_data = &value;
    transaction.tx_size = 1;
    transaction.rx_data = &reply;
    transaction.rx_size = 1;
    transaction.address = PERIPHERAL_ADDRESS;
    
    uint8_t status = tca9548a.transact(transaction);

    Serial.print("Transaction ");
    Serial.print(value);

    if (status == CONTROLLER_TCA9548A_SUCCESS)
    {
      Serial.print(" reply: ");
      Serial.println(reply);
    }
    else
    {
      Serial.println(" failed");
    }

    delay(1000);
  }
}

/* Stop program after transactions are done, reset device to perform transactions again */
void cleanup()
{
  while (1) {}
}

void setup()
{
  Serial.begin(9600);

  uint8_t status = tca9548a.init();
  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    Serial.println(String("Init failed with status ") + status);
    cleanup();
  }
}

void loop()
{
  uint8_t status = tca9548a.enableChannel(PERIPHERAL_CHANNEL);
  if (status == CONTROLLER_TCA9548A_SUCCESS)
  {
    sendTransactions();
    status = tca9548a.disableChannel(PERIPHERAL_CHANNEL);

    if (status != CONTROLLER_TCA9548A_SUCCESS)
    {
      Serial.println(String("Disable channel failed with status ") + status);
    }
  }
  else
  {
    Serial.println(String("Enable channel failed with status ") + status);
  }

  status = tca9548a.deinit();
  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    Serial.println(String("Deinit failed with status ") + status);
  }

  Serial.println("Done");

  cleanup();
}
