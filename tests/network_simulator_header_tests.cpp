#include "EthernetNetworkSimulator.hpp"

#include <iostream>
#include <type_traits>

int main()
{
    static_assert(
        !std::is_abstract<
            SilKitSomeIp::EthernetNetworkSimulator
        >::value,
        "EthernetNetworkSimulator interface is not implemented"
    );

    static_assert(
        std::is_same<
            decltype(
                std::declval<
                    SilKitSomeIp::EthernetNetworkSimulator&
                >().GetStatistics()
            ),
            SilKitSomeIp::EthernetNetworkSimulator::
                Statistics
        >::value,
        "Network simulator statistics type must be visible"
    );

    std::cout
        << "[PASS] EthernetNetworkSimulator interface declarations\n";
    return 0;
}
