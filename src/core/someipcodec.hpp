#pragma once

#include "SomeIpMessage.hpp"

#include <cstdint>
#include <cstddef>

namespace SilKitSomeIp
{

// ==================================================
// SOME/IP Protocol Encoder and Decoder
// ==================================================

class SomeIpCodec
{
public:

    // --------------------------------------------------
    // Encode a SOME/IP message into network bytes
    // --------------------------------------------------

    static Payload Encode(
        const SomeIpMessage& message
    );


    // --------------------------------------------------
    // Decode network bytes into a SOME/IP message
    // --------------------------------------------------

    static SomeIpMessage Decode(
        const Payload& bytes
    );


private:

    // --------------------------------------------------
    // Write 16-bit unsigned integer in network byte order
    // --------------------------------------------------

    static void WriteUint16(
        Payload& buffer,
        std::uint16_t value
    );


    // --------------------------------------------------
    // Write 32-bit unsigned integer in network byte order
    // --------------------------------------------------

    static void WriteUint32(
        Payload& buffer,
        std::uint32_t value
    );


    // --------------------------------------------------
    // Read 16-bit unsigned integer from network bytes
    // --------------------------------------------------

    static std::uint16_t ReadUint16(
        const Payload& buffer,
        std::size_t offset
    );


    // --------------------------------------------------
    // Read 32-bit unsigned integer from network bytes
    // --------------------------------------------------

    static std::uint32_t ReadUint32(
        const Payload& buffer,
        std::size_t offset
    );

};

} // namespace SilKitSomeIp