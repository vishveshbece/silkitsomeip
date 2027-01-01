#include "silkit_someip/SomeIpFactory.hpp"
#include "silkit_someip/SomeIpError.hpp"

#include "SomeIpController.hpp"
#include "SilKitUdpTransport.hpp"

#include <memory>

namespace SilKitSomeIp
{

// ==================================================
// 1. Standalone SOME/IP Controller
// ==================================================

std::unique_ptr<ISomeIpController> CreateController(
    const SomeIpConfig& config
)
{
    return std::make_unique<SomeIpController>(
        config
    );
}


// ==================================================
// 2. SIL Kit Participant-Bound Controller
// ==================================================

std::unique_ptr<ISomeIpController> CreateController(
    SilKit::IParticipant* participant,
    const SomeIpConfig& config
)
{
    // ----------------------------------------------
    // Validate participant
    // ----------------------------------------------

    if (participant == nullptr)
    {
        throw SomeIpError(
            ErrorCode::InvalidArgument,
            "SIL Kit participant cannot be null"
        );
    }

    // ----------------------------------------------
    // Validate basic configuration
    // ----------------------------------------------

    if (config.controllerName.empty())
    {
        throw SomeIpError(
            ErrorCode::InvalidConfiguration,
            "SOME/IP controller name cannot be empty"
        );
    }

    if (config.networkName.empty())
    {
        throw SomeIpError(
            ErrorCode::InvalidConfiguration,
            "Ethernet network name cannot be empty"
        );
    }

    auto transport =
        std::make_unique<SilKitUdpTransport>(
            participant,
            config
        );

    transport->Initialize();
    transport->Start();

    return std::make_unique<SomeIpController>(
        config,
        std::move(transport)
    );
}

} // namespace SilKitSomeIp