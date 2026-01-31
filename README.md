# BitField

A header-only Arduino/PlatformIO library for extracting and inserting arbitrary bit fields from byte arrays. Designed for CAN bus protocols (GMLAN, J1939, UDS) but works with any byte-oriented data.

## Features

- Extract/insert bit fields of any length (1-64 bits)
- GMLAN/Motorola MSB bit ordering (big-endian bit order)
- Signed value support with automatic sign extension
- Single-bit boolean operations
- Byte-order utilities (16/32-bit BE/LE)
- Zero dependencies, header-only
- Works on any Arduino-compatible platform

## Installation

### PlatformIO

Add to `platformio.ini`:

```ini
lib_deps =
    BitField
```

Or copy the `BitField` folder to your project's `lib/` directory.

### Arduino IDE

1. Download the library
2. Sketch → Include Library → Add .ZIP Library
3. Select the downloaded folder

## Quick Start

```cpp
#include <BitField.h>

// CAN frame data (8 bytes)
uint8_t canData[8] = {0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0};

void setup() {
    Serial.begin(115200);

    // Extract a full byte (byte 2)
    uint8_t value = BitField::get<uint8_t>(canData, 2, 7, 8);
    Serial.println(value, HEX);  // 56

    // Extract 12 bits starting at byte 1, bit 7
    uint16_t val12 = BitField::get<uint16_t>(canData, 1, 7, 12);
    Serial.println(val12, HEX);  // 345

    // Extract a single bit
    bool flag = BitField::getBool(canData, 0, 4);  // Bit 4 of byte 0

    // Set a value
    BitField::set(canData, 5, 7, 8, 0xFF);  // Set byte 5 to 0xFF
}

void loop() {}
```

## Bit Numbering (GMLAN/Motorola MSB)

This library uses GMLAN/Motorola MSB bit numbering:

```
Byte:    |    0    |    1    |    2    |
Bits:    |76543210 |76543210 |76543210 |
         |MSB  LSB |MSB  LSB |MSB  LSB |
```

- **startByte**: Zero-indexed byte position
- **startBit**: Bit position within byte (7 = MSB, 0 = LSB)
- **bitLength**: Total bits to extract/insert

Multi-byte values flow from the start bit down to bit 0, then continue from bit 7 of the next byte.

### Example: 10-bit value at byte 1, bit 6

```
Byte 1:  |x6543210|  → 7 bits (bits 6 down to 0)
Byte 2:  |76x-----|  → 3 bits (bits 7 down to 5)
Total: 10 bits
```

## API Reference

### BitFieldDef

Reusable bit field definition:

```cpp
constexpr BitFieldDef ENGINE_RPM(2, 7, 16);  // Byte 2, bit 7, 16 bits
constexpr BitFieldDef OIL_TEMP(5, 7, 8);     // Byte 5, full byte
constexpr BitFieldDef CHECK_ENGINE(0, 2, 1); // Byte 0, bit 2, single bit
```

### Extraction Methods

```cpp
// Unsigned (default uint32_t)
uint16_t rpm = BitField::get<uint16_t>(data, ENGINE_RPM);
uint8_t temp = BitField::get<uint8_t>(data, 5, 7, 8);

// Signed (with sign extension)
int16_t boost = BitField::getSigned<int16_t>(data, BOOST_FIELD);
int8_t offset = BitField::getSigned<int8_t>(data, 3, 7, 8);

// Boolean
bool flag = BitField::getBool(data, 0, 5);
bool flag2 = BitField::getBool(data, FLAG_FIELD);
```

### Insertion Methods

```cpp
// Set value
BitField::set(data, ENGINE_RPM, 3500);
BitField::set(data, 2, 7, 16, rpm);

// Set boolean
BitField::setBool(data, 0, 5, true);
BitField::setBool(data, FLAG_FIELD, false);
```

### Byte Order Utilities

For aligned multi-byte values:

```cpp
// Big-endian (Motorola)
uint16_t val16 = BitField::getU16BE(data, 2);
BitField::setU16BE(data, 2, 0x1234);

uint32_t val32 = BitField::getU32BE(data, 0);
BitField::setU32BE(data, 0, 0x12345678);

// Little-endian (Intel)
uint16_t val16le = BitField::getU16LE(data, 2);
BitField::setU16LE(data, 2, 0x1234);
```

## Usage with CAN Libraries

The library works with any CAN library's message struct. Simply pass the data array:

```cpp
// With ACAN_T4
CANMessage msg;
uint16_t rpm = BitField::get<uint16_t>(msg.data, RPM_FIELD);

// With FlexCAN_T4
CAN_message_t msg;
uint16_t rpm = BitField::get<uint16_t>(msg.buf, RPM_FIELD);

// With MCP_CAN
unsigned char buf[8];
uint16_t rpm = BitField::get<uint16_t>(buf, RPM_FIELD);
```

## Defining Signal Maps

Create reusable signal definitions for your protocol:

```cpp
// signals.h
namespace MyProtocol {
    // Engine data frame (ID 0x100)
    constexpr BitFieldDef ENGINE_RPM(0, 7, 16);
    constexpr BitFieldDef ENGINE_LOAD(2, 7, 8);
    constexpr BitFieldDef COOLANT_TEMP(3, 7, 8);

    // Status frame (ID 0x200)
    constexpr BitFieldDef CHECK_ENGINE(0, 0, 1);
    constexpr BitFieldDef ABS_ACTIVE(0, 1, 1);
    constexpr BitFieldDef CRUISE_ON(0, 2, 1);
}
```

```cpp
// main.cpp
#include "signals.h"

void processEngineData(const uint8_t* data) {
    uint16_t rpm = BitField::get<uint16_t>(data, MyProtocol::ENGINE_RPM);
    uint8_t load = BitField::get<uint8_t>(data, MyProtocol::ENGINE_LOAD);
    int16_t temp = BitField::get<uint8_t>(data, MyProtocol::COOLANT_TEMP) - 40;
}
```

## License

MIT License
