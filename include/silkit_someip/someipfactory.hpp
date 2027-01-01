#pragma once

#include "ISomeIpController.hpp"
#include "SomeIpConfig.hpp"

#include <memory>


// ==================================================
// Forward Declaration of SIL Kit Participant
// ==================================================

namespace SilKit
{
    class IParticipant;
}


namespace SilKitSomeIp
{

// ==================================================
// 1. Standalone SOME/IP Controller Factory
// ==================================================

// Creates a controller without attaching it to
// a SIL Kit participant.
//
// Currently supports local service and method
// registration.
//
// Network-dependent operations remain unavailable
// until the transport integration is implemented.

std::unique_ptr<ISomeIpController> CreateController(
    const SomeIpConfig& config
);


// ==================================================
// 2. SIL Kit Participant-Bound Controller Factory
// ==================================================

// Creates a SOME/IP controller associated with an
// existing SIL Kit participant.
//
// The application owns the participant.
//
// The returned controller must be destroyed before
// the participant is destroyed.
//
// This overload will be implemented after updating
// SomeIpController to own the Ethernet adapter.

std::unique_ptr<ISomeIpController> CreateController(
    SilKit::IParticipant* participant,
    const SomeIpConfig& config
);

} // namespace SilKitSomeIp