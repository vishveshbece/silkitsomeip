#pragma once

#include "silkit_someip/SomeIpTypes.hpp"

#include <cstdint>
#include <array>
#include <vector>

namespace SilKitSomeIp
{

enum class SdEntryType : std::uint8_t
{
    FindService = 0x00,
    OfferService = 0x01,
    StopOfferService = 0x01
};

struct SomeIpSdEntry
{
    SdEntryType type{SdEntryType::FindService};
    std::uint8_t indexFirst{0};
    std::uint8_t indexSecond{0};
    std::uint16_t serviceId{0};
    std::uint16_t instanceId{0};
    std::uint8_t majorVersion{1};
    std::uint32_t ttl{3};
    std::uint32_t minorVersion{0};
};

enum class SdOptionType : std::uint8_t
{
    IPv4Endpoint = 0x04
};

struct SomeIpSdOption
{
    SdOptionType type{
        SdOptionType::IPv4Endpoint
    };
    std::array<std::uint8_t, 4> ipv4{};
    std::uint16_t port{0};
    bool tcp{false};
};

struct SomeIpSdMessage
{
    std::uint32_t flags{0};
    std::vector<SomeIpSdEntry> entries;
    std::vector<SomeIpSdOption> options;
};

class SomeIpSdCodec
{
public:

    static Payload Encode(
        const SomeIpSdMessage& message
    );

    static SomeIpSdMessage Decode(
        const Payload& payload
    );

private:

    static void WriteUint16(
        Payload& buffer,
        std::uint16_t value
    );

    static void WriteUint32(
        Payload& buffer,
        std::uint32_t value
    );

    static std::uint16_t ReadUint16(
        const Payload& buffer,
        std::size_t offset
    );

    static std::uint32_t ReadUint32(
        const Payload& buffer,
        std::size_t offset
    );
};

} // namespace SilKitSomeIp
