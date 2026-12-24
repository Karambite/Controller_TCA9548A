#pragma once

#include "Arduino.h"
#include "Wire.h"

#define CONTROLLER_TCA9548A             (F("0.0.1"))

#define CONTROLLER_TCA9548A_DEFAULT_TARGET_ADDRESS 0X70
#define CONTROLLER_TCA9548A_MIN_TARGET_ADDRESS     0X70
#define CONTROLLER_TCA9548A_MAX_TARGET_ADDRESS     0X77

/* Enum set for the return types for driver */
enum Controller_TCA9548A_Status : uint8_t {
  CONTROLLER_TCA9548A_SUCCESS = 0,
  CONTROLLER_TCA9548A_ERROR,
  CONTROLLER_TCA9548A_INVALID_CHANNEL,
  CONTROLLER_TCA9548A_INVALID_PERIPHERAL_ADDRESS,
  CONTROLLER_TCA9548A_INVALID_MUX_ADDRESS,
  CONTROLLER_TCA9548A_UNINITIALIZED_PINS,
  CONTROLLER_TCA9548A_UNINITIALIZED_DRIVER,
  CONTROLLER_TCA9548A_PANIC
};

/* Enum set that can be used in application */
enum TCA9548A_Channels : uint8_t 
  {
    CHANNEL0,
    CHANNEL1,
    CHANNEL2,
    CHANNEL3,
    CHANNEL4,
    CHANNEL5,
    CHANNEL6,
    MAX_CHANNELS = 7
  };

struct muxAddressPins {
  uint8_t a0;
  uint8_t a1;
  uint8_t a2;
};

struct i2c_transaction {
  const uint8_t *tx_data;
  uint8_t tx_size;
  uint8_t* rx_data;
  uint8_t rx_size;
  uint8_t address;
};

class Controller_TCA9548A
{
public:
  Controller_TCA9548A(muxAddressPins pins = {0xFF, 0xFF, 0xFF}, TwoWire *wire = &Wire);

  uint8_t init();
  uint8_t deinit();
  uint8_t enableChannel(uint8_t channel);
  uint8_t disableChannel(uint8_t channel);
  uint8_t enableAllChannels();
  uint8_t disableAllChannels();
  uint8_t getChannels(uint8_t *channels);
  uint8_t setAddress(uint8_t address);
  uint8_t transact(const i2c_transaction &transaction);

protected:
  uint8_t         _address;
  TwoWire *       _wire;
  uint8_t         _channels_enabled;
  bool            _initialized;
  bool            _mux_initialized;
  muxAddressPins  _muxAddressPins;

private:
  uint8_t _enableChannels(uint8_t channels);
  uint8_t _disableChannels(uint8_t channels);
  uint8_t _checkDuplicate(uint8_t address);
  bool    _checkAddress(uint8_t address);
  uint8_t _transact(const i2c_transaction &transaction);
  bool    _isValidPin(uint8_t pin);
};

