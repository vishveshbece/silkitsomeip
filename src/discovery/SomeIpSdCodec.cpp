#include "SomeIpSdCodec.hpp"

#include <cassert>
#include <iostream>

using namespace SilKitSomeIp;

int main()
{
    SomeIpSdMessage offer;
    offer.flags = 0xC0;

    SomeIpSdEntry entry;
    entry.type =
        SdEntryType::OfferService;
    entry.serviceId = 0x1234;
    entry.instanceId = 0x0001;
    entry.majorVersion = 1;
    entry.ttl = 3;
    entry.minorVersion = 0;
    offer.entries.push_back(entry);

    SomeIpSdOption option;
    option.type =
        SdOptionType::IPv4Endpoint;
    option.ipv4 =
        {192, 168, 10, 10};
    option.port = 30501;
    option.tcp = false;
    offer.options.push_back(option);

    const Payload encoded =
        SomeIpSdCodec::Encode(
            offer
        );

    assert(encoded.size() == 40);

    // Exact wire bytes of the IPv4 endpoint option
    const Payload expectedOption{
        0x00, 0x09, 0x04, 0x00,
        192, 168, 10, 10,
        0x00, 0x11, 0x77, 0x25};
    assert(Payload(encoded.end() - 12, encoded.end()) ==
        expectedOption);

    // One option referenced in the first run
    assert(encoded[11] == 0x10);

    const SomeIpSdMessage decoded =
        SomeIpSdCodec::Decode(
            encoded
        );

    assert(decoded.flags == 0xC0);
    assert(decoded.entries.size() == 1);
    assert(decoded.entries[0].type ==
        SdEntryType::OfferService);
    assert(decoded.entries[0].serviceId ==
        0x1234);
    assert(decoded.entries[0].instanceId ==
        0x0001);
    assert(decoded.entries[0].ttl == 3);
    assert(decoded.options.size() == 1);
    assert(decoded.options[0].ipv4[0] == 192);
    assert(decoded.options[0].ipv4[1] == 168);
    assert(decoded.options[0].ipv4[2] == 10);
    assert(decoded.options[0].ipv4[3] == 10);
    assert(decoded.options[0].port ==
        30501);

    bool malformedRejected = false;

    try
    {
        SomeIpSdCodec::Decode(
            {0xC0, 0, 0, 0,
             0, 0, 0, 1}
        );
    }
    catch (const SomeIpError&)
    {
        malformedRejected = true;
    }

    assert(malformedRejected);

    std::cout
        << "[PASS] SOME/IP-SD OfferService encoding\n";
    std::cout
        << "[PASS] SOME/IP-SD entry/option round trip\n";
    std::cout
        << "[PASS] SOME/IP-SD malformed length rejection\n";

    return 0;
}
