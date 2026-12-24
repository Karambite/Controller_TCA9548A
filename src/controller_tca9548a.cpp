#include "controller_tca9548a.h"

Controller_TCA9548A::Controller_TCA9548A(muxAddressPins muxAddressPins, TwoWire *wire)
{
  _address = CONTROLLER_TCA9548A_DEFAULT_TARGET_ADDRESS;
  _wire = wire;
  _channels_enabled = 0;
  _initialized = false;
  _mux_initialized = false;
  _muxAddressPins = muxAddressPins;
}

uint8_t Controller_TCA9548A::init()
{
  if (_initialized)
  {
    return CONTROLLER_TCA9548A_SUCCESS;
  }

  _wire->begin();

  /* Catches both cases where mux pins are not set and application sets 0xFF as a pin. */
  if (_muxAddressPins.a0 != 0xFF || _muxAddressPins.a1 != 0xFF || _muxAddressPins.a2 != 0xFF)
  {
    if (!_isValidPin(_muxAddressPins.a0) || !_isValidPin(_muxAddressPins.a1) || !_isValidPin(_muxAddressPins.a2))
    {
      return CONTROLLER_TCA9548A_UNINITIALIZED_PINS;
    }
    if (_muxAddressPins.a0 == _muxAddressPins.a1 || _muxAddressPins.a0 == _muxAddressPins.a2 || _muxAddressPins.a1 == _muxAddressPins.a2)
    {
      return CONTROLLER_TCA9548A_UNINITIALIZED_PINS;
    }

    pinMode(_muxAddressPins.a0, OUTPUT);
    pinMode(_muxAddressPins.a1, OUTPUT);
    pinMode(_muxAddressPins.a2, OUTPUT);
    _mux_initialized = true;

    uint8_t status = setAddress(_address);
    if (status != CONTROLLER_TCA9548A_SUCCESS)
    {
      return status;
    }
  }

  /* Start with all channels closed */
  uint8_t status = _disableChannels(0);
  if (status == CONTROLLER_TCA9548A_SUCCESS)
  {
    _initialized = true;
  }
  return status;
}

uint8_t Controller_TCA9548A::deinit()
{
  uint8_t status = _disableChannels(0);
  _initialized = false;
  return status;
}

/* Enables one channel per call and keeps the others open */
uint8_t Controller_TCA9548A::enableChannel(uint8_t channel)
{
  if (!_initialized)
  {
    return CONTROLLER_TCA9548A_UNINITIALIZED_DRIVER;
  }
  if (channel > MAX_CHANNELS)
  {
    return CONTROLLER_TCA9548A_INVALID_CHANNEL;
  }
  return _enableChannels(_channels_enabled | (1 << channel));
}

uint8_t Controller_TCA9548A::disableChannel(uint8_t channel)
{
  if (!_initialized)
  {
    return CONTROLLER_TCA9548A_UNINITIALIZED_DRIVER;
  }
  if (channel > MAX_CHANNELS)
  {
    return CONTROLLER_TCA9548A_INVALID_CHANNEL;
  }
  return _disableChannels(_channels_enabled & ~(1 << channel));
}

uint8_t Controller_TCA9548A::enableAllChannels()
{
  if (!_initialized)
  {
    return CONTROLLER_TCA9548A_UNINITIALIZED_DRIVER;
  }
  return _enableChannels(0xFF);
}

uint8_t Controller_TCA9548A::disableAllChannels()
{
  if (!_initialized)
  {
    return CONTROLLER_TCA9548A_UNINITIALIZED_DRIVER;
  }
  return _disableChannels(0);
}

uint8_t Controller_TCA9548A::setAddress(uint8_t address)
{
  if (address < CONTROLLER_TCA9548A_MIN_TARGET_ADDRESS || address > CONTROLLER_TCA9548A_MAX_TARGET_ADDRESS)
  {
    return CONTROLLER_TCA9548A_INVALID_MUX_ADDRESS;
  }
  if (!_mux_initialized)
  {
    return CONTROLLER_TCA9548A_UNINITIALIZED_PINS;
  }

  uint8_t bits = address - CONTROLLER_TCA9548A_DEFAULT_TARGET_ADDRESS;
  digitalWrite(_muxAddressPins.a0, bits & 0x01);
  digitalWrite(_muxAddressPins.a1, (bits >> 1) & 0x01);
  digitalWrite(_muxAddressPins.a2, (bits >> 2) & 0x01);
  delayMicroseconds(5);
  _address = address;

  return CONTROLLER_TCA9548A_SUCCESS;
}

uint8_t Controller_TCA9548A::transact(const i2c_transaction &transaction)
{
  if (!_initialized)
  {
    return CONTROLLER_TCA9548A_UNINITIALIZED_DRIVER;
  }
  /* A peripheral can not have the same address as the TCA9548A */
  if (transaction.address == _address)
  {
    return CONTROLLER_TCA9548A_INVALID_PERIPHERAL_ADDRESS;
  }

  uint8_t status = _checkDuplicate(transaction.address);
  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    return status;
  }

  return _transact(transaction);
}

/* Reads the channel mask from the mux into *channels */
uint8_t Controller_TCA9548A::getChannels(uint8_t *channels)
{
  if (!_initialized)
  {
    return CONTROLLER_TCA9548A_UNINITIALIZED_DRIVER;
  }
  if (channels == nullptr)
  {
    return CONTROLLER_TCA9548A_ERROR;
  }

  i2c_transaction t = {nullptr, 0, channels, 1, _address};
  uint8_t status = _transact(t);
  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    return status;
  }

  if (*channels != _channels_enabled)
  {
    return CONTROLLER_TCA9548A_PANIC;
  }
  return CONTROLLER_TCA9548A_SUCCESS;
}

/* The only function that writes to the mux */
uint8_t Controller_TCA9548A::_enableChannels(uint8_t channels)
{
  i2c_transaction t = {&channels, 1, nullptr, 0, _address};
  uint8_t status = _transact(t);

  if (status == CONTROLLER_TCA9548A_SUCCESS)
  {
    _channels_enabled = channels;
  }
  return status;
}

/* channels is the mask of channels that stay open */
uint8_t Controller_TCA9548A::_disableChannels(uint8_t channels)
{
  i2c_transaction t = {&channels, 1, nullptr, 0, _address};
  uint8_t status = _transact(t);

  if (status == CONTROLLER_TCA9548A_SUCCESS)
  {
    _channels_enabled = channels;
  }
  return status;
}

bool Controller_TCA9548A::_checkAddress(uint8_t address)
{
  _wire->beginTransmission(address);
  return (_wire->endTransmission() == 0);
}

/* Fails if more than one open channel has a device at this address */
uint8_t Controller_TCA9548A::_checkDuplicate(uint8_t address)
{
  const uint8_t saved = _channels_enabled;

  /* With zero or one channel open there is nothing to compare */
  if ((saved & (saved - 1)) == 0)
  {
    return CONTROLLER_TCA9548A_SUCCESS;
  }

  uint8_t status = _disableChannels(0);
  uint8_t matches = 0;

  /* A device on the main bus would answer on every channel, so skip the count */
  if (status == CONTROLLER_TCA9548A_SUCCESS && !_checkAddress(address))
  {
    for (uint8_t channel = 0; channel < 8; channel++)
    {
      if (saved & (1 << channel))
      {
        status = _enableChannels(1 << channel);
        if (status != CONTROLLER_TCA9548A_SUCCESS)
        {
          break;
        }
        if (_checkAddress(address))
        {
          matches++;
        }
      }
    }
  }

  /* Always try to restore the channels that were open */
  uint8_t restore_status = _enableChannels(saved);

  if (status != CONTROLLER_TCA9548A_SUCCESS)
  {
    return status;
  }
  if (restore_status != CONTROLLER_TCA9548A_SUCCESS)
  {
    return restore_status;
  }
  if (matches > 1)
  {
    return CONTROLLER_TCA9548A_INVALID_PERIPHERAL_ADDRESS;
  }
  return CONTROLLER_TCA9548A_SUCCESS;
}

uint8_t Controller_TCA9548A::_transact(const i2c_transaction &transaction)
{
  _wire->beginTransmission(transaction.address);
  _wire->write(transaction.tx_data, transaction.tx_size);
  if (_wire->endTransmission() != 0)
  {
    return CONTROLLER_TCA9548A_ERROR;
  }

  if (transaction.rx_data == nullptr || transaction.rx_size == 0)
  {
    return CONTROLLER_TCA9548A_SUCCESS;
  }

  _wire->requestFrom(transaction.address, transaction.rx_size);

  uint8_t count = 0;
  while (_wire->available() && count < transaction.rx_size)
  {
    transaction.rx_data[count++] = _wire->read();
  }

  if (count != transaction.rx_size)
  {
    return CONTROLLER_TCA9548A_ERROR;
  }
  return CONTROLLER_TCA9548A_SUCCESS;
}

bool Controller_TCA9548A::_isValidPin(uint8_t pin)
{
  if (pin >= NUM_DIGITAL_PINS)
  {
    return false;
  }
  if (pin == SDA || pin == SCL)
  {
    return false;
  }
  if (pin == 0 || pin == 1)
  {
    return false;
  }
  return true;
}
