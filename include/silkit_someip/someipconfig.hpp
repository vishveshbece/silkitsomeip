#pragma once

#include "SomeIpTypes.hpp"

#include <cstdint>
#include <string>
#include <chrono>

namespace SilKitSomeIp
{

// --------------------------------------------------
// 1. Transport Protocol
// --------------------------------------------------

enum class TransportProtocol
{
    UDP,
    TCP
};


// --------------------------------------------------
// 2. Network Endpoint
// --------------------------------------------------

struct Endpoint
{
    std::string ipAddress;

    std::uint16_t port{0};
};


// --------------------------------------------------
// 3. SOME/IP Controller Configuration
// --------------------------------------------------

struct SomeIpConfig
{
    // Controller identity
    std::string controllerName{"SomeIp1"};

    // SIL Kit Ethernet network name
    std::string networkName{"EthernetNetwork"};

    // Local network configuration
    std::string localIpAddress{"192.168.10.2"};

    std::string subnetMask{"255.255.255.0"};

    std::string macAddress{"02:00:00:00:00:02"};

    // Local SOME/IP communication port
    std::uint16_t localPort{30501};

    // SOME/IP client identifier
    ClientId clientId{0x0100};

    // Initial transport protocol
    TransportProtocol transport{
        TransportProtocol::UDP
    };

    // Request timeout
    std::chrono::milliseconds requestTimeout{1000};

    // Enable SOME/IP Service Discovery
    bool enableServiceDiscovery{true};

    // SOME/IP-SD multicast address
    std::string serviceDiscoveryMulticastIp{
        "224.244.224.245"
    };

    // SOME/IP-SD port
    std::uint16_t serviceDiscoveryPort{30490};
};

} // namespace SilKitSomeIp