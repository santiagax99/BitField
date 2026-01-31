/**
 * @file BitField.h
 * @brief Bit field extraction and insertion for CAN/automotive protocols
 * @version 1.0.0
 * @license MIT
 *
 * A header-only library for extracting and inserting arbitrary bit fields
 * from/to byte arrays. Designed for CAN bus protocols (GMLAN, J1939, etc.)
 * but works with any byte-oriented data.
 *
 * Bit numbering convention (GMLAN/Motorola MSB):
 * - Within each byte, bit 7 is MSB, bit 0 is LSB
 * - Multi-byte values start at the specified bit and continue into
 *   subsequent bytes (big-endian bit order)
 *
 * Example: A 10-bit signal starting at byte 1, bit 6:
 *   Byte 1: bits [6:0] = 7 bits
 *   Byte 2: bits [7:5] = 3 bits
 *   Total: 10 bits
 */

#ifndef BIT_FIELD_H
#define BIT_FIELD_H

#include <stdint.h>

#if defined(__cplusplus) && __cplusplus >= 201103L
    #include <type_traits>
    #define BITFIELD_HAS_TYPE_TRAITS 1
#else
    #define BITFIELD_HAS_TYPE_TRAITS 0
#endif

/**
 * @brief Defines a bit field location within a data frame
 *
 * Use this struct to define reusable signal definitions that can be
 * passed to BitField::get() and BitField::set().
 */
struct BitFieldDef {
    uint8_t startByte;    ///< Starting byte index (0-based)
    uint8_t startBit;     ///< Starting bit within byte (0-7, where 7 is MSB)
    uint8_t bitLength;    ///< Total number of bits (1-64)

#ifdef __cplusplus
    constexpr BitFieldDef(uint8_t byte, uint8_t bit, uint8_t length)
        : startByte(byte), startBit(bit), bitLength(length) {}
#endif
};

/**
 * @brief Static utility class for bit field extraction and insertion
 *
 * All methods are static and operate on raw byte arrays.
 * Designed for zero-overhead abstraction on embedded systems.
 *
 * @note This class uses GMLAN/Motorola MSB bit ordering by default.
 * For Intel/little-endian bit ordering, use the LE variants.
 */
class BitField {
public:
    // =========================================================================
    // Unsigned extraction
    // =========================================================================

    /**
     * @brief Extract an unsigned value from a bit field
     *
     * @tparam T Return type (uint8_t, uint16_t, uint32_t, uint64_t)
     * @param data Pointer to data array
     * @param def Bit field definition
     * @return Extracted value
     */
    template<typename T = uint32_t>
    static T get(const uint8_t* data, const BitFieldDef& def) {
#if BITFIELD_HAS_TYPE_TRAITS
        static_assert(std::is_unsigned<T>::value, "Use getSigned for signed types");
#endif
        return static_cast<T>(extractBits(data, def.startByte, def.startBit, def.bitLength));
    }

    /**
     * @brief Extract an unsigned value using inline parameters
     *
     * @tparam T Return type
     * @param data Pointer to data array
     * @param startByte Starting byte index
     * @param startBit Starting bit within byte (0-7, 7=MSB)
     * @param bitLength Number of bits to extract
     * @return Extracted value
     */
    template<typename T = uint32_t>
    static T get(const uint8_t* data, uint8_t startByte, uint8_t startBit, uint8_t bitLength) {
        return static_cast<T>(extractBits(data, startByte, startBit, bitLength));
    }

    // =========================================================================
    // Signed extraction
    // =========================================================================

    /**
     * @brief Extract a signed value from a bit field (sign-extended)
     *
     * @tparam T Return type (int8_t, int16_t, int32_t, int64_t)
     * @param data Pointer to data array
     * @param def Bit field definition
     * @return Extracted value with sign extension
     */
    template<typename T = int32_t>
    static T getSigned(const uint8_t* data, const BitFieldDef& def) {
#if BITFIELD_HAS_TYPE_TRAITS
        static_assert(std::is_signed<T>::value, "Use get for unsigned types");
#endif
        uint64_t raw = extractBits(data, def.startByte, def.startBit, def.bitLength);
        return signExtend<T>(raw, def.bitLength);
    }

    /**
     * @brief Extract a signed value using inline parameters
     */
    template<typename T = int32_t>
    static T getSigned(const uint8_t* data, uint8_t startByte, uint8_t startBit, uint8_t bitLength) {
        uint64_t raw = extractBits(data, startByte, startBit, bitLength);
        return signExtend<T>(raw, bitLength);
    }

    // =========================================================================
    // Boolean extraction
    // =========================================================================

    /**
     * @brief Extract a single bit as boolean
     *
     * @param data Pointer to data array
     * @param byteIndex Byte index (0-based)
     * @param bitIndex Bit index within byte (0-7, 7=MSB)
     * @return Boolean value
     */
    static bool getBool(const uint8_t* data, uint8_t byteIndex, uint8_t bitIndex) {
        return (data[byteIndex] & (1 << bitIndex)) != 0;
    }

    /**
     * @brief Extract a single bit using BitFieldDef
     */
    static bool getBool(const uint8_t* data, const BitFieldDef& def) {
        return getBool(data, def.startByte, def.startBit);
    }

    // =========================================================================
    // Value insertion
    // =========================================================================

    /**
     * @brief Set a value into a bit field
     *
     * @tparam T Value type
     * @param data Pointer to data array
     * @param def Bit field definition
     * @param value Value to insert
     */
    template<typename T>
    static void set(uint8_t* data, const BitFieldDef& def, T value) {
        insertBits(data, def.startByte, def.startBit, def.bitLength,
                   static_cast<uint64_t>(value));
    }

    /**
     * @brief Set a value using inline parameters
     */
    template<typename T>
    static void set(uint8_t* data, uint8_t startByte, uint8_t startBit, uint8_t bitLength, T value) {
        insertBits(data, startByte, startBit, bitLength, static_cast<uint64_t>(value));
    }

    /**
     * @brief Set a single bit
     *
     * @param data Pointer to data array
     * @param byteIndex Byte index
     * @param bitIndex Bit index within byte (0-7, 7=MSB)
     * @param value Boolean value to set
     */
    static void setBool(uint8_t* data, uint8_t byteIndex, uint8_t bitIndex, bool value) {
        if (value) {
            data[byteIndex] |= (1 << bitIndex);
        } else {
            data[byteIndex] &= ~(1 << bitIndex);
        }
    }

    /**
     * @brief Set a single bit using BitFieldDef
     */
    static void setBool(uint8_t* data, const BitFieldDef& def, bool value) {
        setBool(data, def.startByte, def.startBit, value);
    }

    // =========================================================================
    // Byte order utilities
    // =========================================================================

    /**
     * @brief Extract a 16-bit big-endian value
     */
    static uint16_t getU16BE(const uint8_t* data, uint8_t byteIndex) {
        return (static_cast<uint16_t>(data[byteIndex]) << 8) |
               static_cast<uint16_t>(data[byteIndex + 1]);
    }

    /**
     * @brief Extract a 16-bit little-endian value
     */
    static uint16_t getU16LE(const uint8_t* data, uint8_t byteIndex) {
        return static_cast<uint16_t>(data[byteIndex]) |
               (static_cast<uint16_t>(data[byteIndex + 1]) << 8);
    }

    /**
     * @brief Extract a 32-bit big-endian value
     */
    static uint32_t getU32BE(const uint8_t* data, uint8_t byteIndex) {
        return (static_cast<uint32_t>(data[byteIndex]) << 24) |
               (static_cast<uint32_t>(data[byteIndex + 1]) << 16) |
               (static_cast<uint32_t>(data[byteIndex + 2]) << 8) |
               static_cast<uint32_t>(data[byteIndex + 3]);
    }

    /**
     * @brief Extract a 32-bit little-endian value
     */
    static uint32_t getU32LE(const uint8_t* data, uint8_t byteIndex) {
        return static_cast<uint32_t>(data[byteIndex]) |
               (static_cast<uint32_t>(data[byteIndex + 1]) << 8) |
               (static_cast<uint32_t>(data[byteIndex + 2]) << 16) |
               (static_cast<uint32_t>(data[byteIndex + 3]) << 24);
    }

    /**
     * @brief Set a 16-bit big-endian value
     */
    static void setU16BE(uint8_t* data, uint8_t byteIndex, uint16_t value) {
        data[byteIndex] = static_cast<uint8_t>(value >> 8);
        data[byteIndex + 1] = static_cast<uint8_t>(value);
    }

    /**
     * @brief Set a 16-bit little-endian value
     */
    static void setU16LE(uint8_t* data, uint8_t byteIndex, uint16_t value) {
        data[byteIndex] = static_cast<uint8_t>(value);
        data[byteIndex + 1] = static_cast<uint8_t>(value >> 8);
    }

    /**
     * @brief Set a 32-bit big-endian value
     */
    static void setU32BE(uint8_t* data, uint8_t byteIndex, uint32_t value) {
        data[byteIndex] = static_cast<uint8_t>(value >> 24);
        data[byteIndex + 1] = static_cast<uint8_t>(value >> 16);
        data[byteIndex + 2] = static_cast<uint8_t>(value >> 8);
        data[byteIndex + 3] = static_cast<uint8_t>(value);
    }

    /**
     * @brief Set a 32-bit little-endian value
     */
    static void setU32LE(uint8_t* data, uint8_t byteIndex, uint32_t value) {
        data[byteIndex] = static_cast<uint8_t>(value);
        data[byteIndex + 1] = static_cast<uint8_t>(value >> 8);
        data[byteIndex + 2] = static_cast<uint8_t>(value >> 16);
        data[byteIndex + 3] = static_cast<uint8_t>(value >> 24);
    }

private:
    /**
     * @brief Core bit extraction algorithm (GMLAN/Motorola MSB)
     *
     * Handles arbitrary bit positions spanning multiple bytes.
     * Reads from startBit down to 0 in first byte, then continues
     * from bit 7 down in subsequent bytes.
     */
    static uint64_t extractBits(const uint8_t* data, uint8_t startByte,
                                uint8_t startBit, uint8_t bitLength) {
        uint64_t result = 0;
        uint8_t bitsRemaining = bitLength;
        uint8_t currentByte = startByte;
        uint8_t currentBit = startBit;

        while (bitsRemaining > 0) {
            // How many bits can we read from current byte?
            uint8_t bitsInThisByte = currentBit + 1;  // bits from currentBit down to 0
            uint8_t bitsToRead = (bitsRemaining < bitsInThisByte) ? bitsRemaining : bitsInThisByte;

            // Create mask for the bits we want
            uint8_t shift = currentBit - bitsToRead + 1;
            uint8_t mask = ((1 << bitsToRead) - 1) << shift;

            // Extract bits and add to result
            uint8_t extracted = (data[currentByte] & mask) >> shift;
            result = (result << bitsToRead) | extracted;

            bitsRemaining -= bitsToRead;
            currentByte++;
            currentBit = 7;  // Start at MSB for subsequent bytes
        }

        return result;
    }

    /**
     * @brief Core bit insertion algorithm (GMLAN/Motorola MSB)
     *
     * Handles arbitrary bit positions spanning multiple bytes.
     */
    static void insertBits(uint8_t* data, uint8_t startByte, uint8_t startBit,
                           uint8_t bitLength, uint64_t value) {
        uint8_t bitsRemaining = bitLength;
        uint8_t currentByte = startByte;
        uint8_t currentBit = startBit;

        // Work through bytes, inserting bits from MSB of value first
        uint8_t valueShift = bitLength;  // Start from top of value

        while (bitsRemaining > 0) {
            // How many bits can we write to current byte?
            uint8_t bitsInThisByte = currentBit + 1;
            uint8_t bitsToWrite = (bitsRemaining < bitsInThisByte) ? bitsRemaining : bitsInThisByte;

            // Extract the bits from value
            valueShift -= bitsToWrite;
            uint8_t valueBits = (value >> valueShift) & ((1 << bitsToWrite) - 1);

            // Position in the byte
            uint8_t shift = currentBit - bitsToWrite + 1;
            uint8_t mask = ((1 << bitsToWrite) - 1) << shift;

            // Clear and set bits
            data[currentByte] = (data[currentByte] & ~mask) | (valueBits << shift);

            bitsRemaining -= bitsToWrite;
            currentByte++;
            currentBit = 7;
        }
    }

    /**
     * @brief Sign-extend a value based on its bit length
     */
    template<typename T>
    static T signExtend(uint64_t value, uint8_t bitLength) {
        if (bitLength >= 64) {
            return static_cast<T>(value);
        }

        uint64_t signBit = 1ULL << (bitLength - 1);
        if (value & signBit) {
            // Negative - extend sign bits
            uint64_t mask = ~((1ULL << bitLength) - 1);
            return static_cast<T>(value | mask);
        }
        return static_cast<T>(value);
    }
};

#endif // BIT_FIELD_H
