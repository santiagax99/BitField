/**
 * BitField Library - Basic Usage Example
 *
 * Demonstrates extraction and insertion of bit fields
 * from byte arrays, typical for CAN bus protocols.
 */

#include <BitField.h>

// Define reusable bit field definitions
// Format: BitFieldDef(startByte, startBit, bitLength)
// startBit: 7 = MSB, 0 = LSB within the byte

constexpr BitFieldDef ENGINE_RPM(0, 7, 16);      // Bytes 0-1, 16 bits
constexpr BitFieldDef ENGINE_LOAD(2, 7, 8);      // Byte 2, 8 bits
constexpr BitFieldDef COOLANT_TEMP(3, 7, 8);     // Byte 3, 8 bits
constexpr BitFieldDef THROTTLE_POS(4, 7, 10);    // Bytes 4-5, 10 bits
constexpr BitFieldDef CHECK_ENGINE(6, 0, 1);     // Byte 6, bit 0
constexpr BitFieldDef SIGNED_VALUE(7, 7, 8);     // Byte 7, signed 8-bit

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 3000);

    Serial.println("BitField Library Example");
    Serial.println("========================\n");

    // Simulated CAN frame data
    uint8_t frameData[8] = {
        0x0B, 0xB8,  // RPM = 3000 (0x0BB8)
        0x50,        // Load = 80 (0x50)
        0x5A,        // Coolant = 90 + 40 offset = 50°C raw (0x5A = 90)
        0x33, 0x80,  // Throttle = 206 (0x0CE in 10 bits)
        0x01,        // Flags: check engine ON
        0xE0         // Signed value = -32 (0xE0)
    };

    Serial.println("--- Extraction Examples ---\n");

    // Extract unsigned values
    uint16_t rpm = BitField::get<uint16_t>(frameData, ENGINE_RPM);
    Serial.print("Engine RPM: ");
    Serial.println(rpm);

    uint8_t load = BitField::get<uint8_t>(frameData, ENGINE_LOAD);
    Serial.print("Engine Load: ");
    Serial.print(load);
    Serial.println("%");

    uint8_t coolantRaw = BitField::get<uint8_t>(frameData, COOLANT_TEMP);
    int coolantC = coolantRaw - 40;  // Apply offset
    Serial.print("Coolant Temp: ");
    Serial.print(coolantC);
    Serial.println(" C");

    // 10-bit value spanning two bytes
    uint16_t throttle = BitField::get<uint16_t>(frameData, THROTTLE_POS);
    Serial.print("Throttle (10-bit): ");
    Serial.println(throttle);

    // Boolean extraction
    bool checkEngine = BitField::getBool(frameData, CHECK_ENGINE);
    Serial.print("Check Engine Light: ");
    Serial.println(checkEngine ? "ON" : "OFF");

    // Signed value extraction
    int8_t signedVal = BitField::getSigned<int8_t>(frameData, SIGNED_VALUE);
    Serial.print("Signed Value: ");
    Serial.println(signedVal);

    Serial.println("\n--- Insertion Examples ---\n");

    // Modify the frame
    uint8_t modifiedFrame[8];
    memcpy(modifiedFrame, frameData, 8);

    // Set new RPM
    BitField::set(modifiedFrame, ENGINE_RPM, (uint16_t)4500);
    Serial.print("New RPM: ");
    Serial.println(BitField::get<uint16_t>(modifiedFrame, ENGINE_RPM));

    // Toggle check engine light
    BitField::setBool(modifiedFrame, CHECK_ENGINE, false);
    Serial.print("Check Engine: ");
    Serial.println(BitField::getBool(modifiedFrame, CHECK_ENGINE) ? "ON" : "OFF");

    // Set 10-bit throttle
    BitField::set(modifiedFrame, THROTTLE_POS, (uint16_t)512);
    Serial.print("New Throttle: ");
    Serial.println(BitField::get<uint16_t>(modifiedFrame, THROTTLE_POS));

    Serial.println("\n--- Inline Parameter Examples ---\n");

    // Extract without predefined BitFieldDef
    uint16_t inlineRpm = BitField::get<uint16_t>(frameData, 0, 7, 16);
    Serial.print("Inline RPM extraction: ");
    Serial.println(inlineRpm);

    // Extract single byte
    uint8_t byte5 = BitField::get<uint8_t>(frameData, 5, 7, 8);
    Serial.print("Byte 5: 0x");
    Serial.println(byte5, HEX);

    Serial.println("\n--- Byte Order Utilities ---\n");

    // Big-endian 16-bit (same as get with 16-bit field at byte boundary)
    uint16_t be16 = BitField::getU16BE(frameData, 0);
    Serial.print("Bytes 0-1 as BE16: 0x");
    Serial.println(be16, HEX);

    // Little-endian 16-bit
    uint16_t le16 = BitField::getU16LE(frameData, 0);
    Serial.print("Bytes 0-1 as LE16: 0x");
    Serial.println(le16, HEX);

    Serial.println("\n--- Frame Dump ---\n");

    Serial.print("Original: ");
    printFrame(frameData, 8);

    Serial.print("Modified: ");
    printFrame(modifiedFrame, 8);

    Serial.println("\nExample complete.");
}

void loop() {
    // Nothing to do in loop
}

void printFrame(const uint8_t* data, uint8_t len) {
    for (uint8_t i = 0; i < len; i++) {
        if (data[i] < 0x10) Serial.print("0");
        Serial.print(data[i], HEX);
        Serial.print(" ");
    }
    Serial.println();
}
