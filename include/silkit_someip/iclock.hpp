#pragma once

#include <chrono>
#include <cstdint>

namespace SilKitSomeIp
{

// ==================================================
// 1. Common Time Types
// ==================================================

using SimulationTime =
    std::chrono::nanoseconds;

using TimeDuration =
    std::chrono::nanoseconds;


// ==================================================
// 2. Clock Interface
// ==================================================

class IClock
{
public:

    // ----------------------------------------------
    // Virtual Destructor
    // ----------------------------------------------

    virtual ~IClock() = default;


    // ----------------------------------------------
    // Get Current Time
    // ----------------------------------------------

    virtual SimulationTime Now() const = 0;

};


// ==================================================
// 3. Real-Time Clock Implementation
// ==================================================

class SteadyClock final : public IClock
{
public:

    // ----------------------------------------------
    // Constructor
    // ----------------------------------------------

    SteadyClock()
        : _startTime(
            std::chrono::steady_clock::now()
        )
    {
    }


    // ----------------------------------------------
    // Get Elapsed Time
    // ----------------------------------------------

    SimulationTime Now() const override
    {
        const auto currentTime =
            std::chrono::steady_clock::now();

        return std::chrono::duration_cast<
            SimulationTime
        >(
            currentTime - _startTime
        );
    }


private:

    std::chrono::steady_clock::time_point
        _startTime;

};

} // namespace SilKitSomeIp