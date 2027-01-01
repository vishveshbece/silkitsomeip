#pragma once

#include "silkit_someip/SomeIpError.hpp"

#include <functional>
#include <mutex>
#include <utility>

namespace SilKitSomeIp
{

// ==================================================
// 1. SOME/IP Lifecycle State
// ==================================================

enum class SomeIpLifecycleState
{
    Created,

    CommunicationReady,

    Running,

    Stopping,

    Stopped
};


// ==================================================
// 2. Lifecycle Adapter
// ==================================================

class SilKitLifecycleAdapter
{
public:

    // ----------------------------------------------
    // Lifecycle Callback Type
    // ----------------------------------------------

    using LifecycleHandler =
        std::function<void()>;


    // ----------------------------------------------
    // Constructor
    // ----------------------------------------------

    SilKitLifecycleAdapter() = default;


    // ----------------------------------------------
    // Destructor
    // ----------------------------------------------

    ~SilKitLifecycleAdapter() = default;


    // ----------------------------------------------
    // Disable Copying
    // ----------------------------------------------

    SilKitLifecycleAdapter(
        const SilKitLifecycleAdapter&
    ) = delete;

    SilKitLifecycleAdapter& operator=(
        const SilKitLifecycleAdapter&
    ) = delete;


    // ----------------------------------------------
    // Register Communication Ready Handler
    // ----------------------------------------------

    void SetCommunicationReadyHandler(
        LifecycleHandler handler
    )
    {
        std::lock_guard<std::mutex> lock(_mutex);

        EnsureCreated();

        _communicationReadyHandler = std::move(handler);
    }


    // ----------------------------------------------
    // Register Running Handler
    // ----------------------------------------------

    void SetRunningHandler(
        LifecycleHandler handler
    )
    {
        std::lock_guard<std::mutex> lock(_mutex);

        EnsureCreated();

        _runningHandler = std::move(handler);
    }


    // ----------------------------------------------
    // Register Stopping Handler
    // ----------------------------------------------

    void SetStoppingHandler(
        LifecycleHandler handler
    )
    {
        std::lock_guard<std::mutex> lock(_mutex);

        EnsureCreated();

        _stoppingHandler = std::move(handler);
    }


    // ----------------------------------------------
    // Communication Ready Notification
    // ----------------------------------------------

    void OnCommunicationReady()
    {
        LifecycleHandler handler;

        {
            std::lock_guard<std::mutex> lock(_mutex);

            if (_state != SomeIpLifecycleState::Created)
            {
                throw SomeIpError(
                    ErrorCode::InvalidState,
                    "Invalid communication-ready transition"
                );
            }

            _state = SomeIpLifecycleState::CommunicationReady;

            handler = _communicationReadyHandler;
        }

        if (handler)
        {
            handler();
        }
    }


    // ----------------------------------------------
    // Running Notification
    // ----------------------------------------------

    void OnRunning()
    {
        LifecycleHandler handler;

        {
            std::lock_guard<std::mutex> lock(_mutex);

            if (_state !=
                SomeIpLifecycleState::CommunicationReady)
            {
                throw SomeIpError(
                    ErrorCode::InvalidState,
                    "Invalid running transition"
                );
            }

            _state = SomeIpLifecycleState::Running;

            handler = _runningHandler;
        }

        if (handler)
        {
            handler();
        }
    }


    // ----------------------------------------------
    // Stopping Notification
    // ----------------------------------------------

    void OnStopping()
    {
        LifecycleHandler handler;

        {
            std::lock_guard<std::mutex> lock(_mutex);

            if (_state == SomeIpLifecycleState::Stopped ||
                _state == SomeIpLifecycleState::Stopping)
            {
                return;
            }

            _state = SomeIpLifecycleState::Stopping;

            handler = _stoppingHandler;
        }

        if (handler)
        {
            handler();
        }
    }


    // ----------------------------------------------
    // Stopped Notification
    // ----------------------------------------------

    void OnStopped()
    {
        std::lock_guard<std::mutex> lock(_mutex);

        if (_state != SomeIpLifecycleState::Stopping)
        {
            throw SomeIpError(
                ErrorCode::InvalidState,
                "Cannot enter Stopped before Stopping"
            );
        }

        _state = SomeIpLifecycleState::Stopped;
    }


    // ----------------------------------------------
    // Get Current State
    // ----------------------------------------------

    SomeIpLifecycleState GetState() const
    {
        std::lock_guard<std::mutex> lock(_mutex);

        return _state;
    }


private:

    // ----------------------------------------------
    // Validate Configuration State
    // ----------------------------------------------

    void EnsureCreated() const
    {
        if (_state != SomeIpLifecycleState::Created)
        {
            throw SomeIpError(
                ErrorCode::InvalidState,
                "Lifecycle handlers must be registered "
                "before communication starts"
            );
        }
    }


    // ----------------------------------------------
    // Current Lifecycle State
    // ----------------------------------------------

    SomeIpLifecycleState _state{
        SomeIpLifecycleState::Created
    };


    // ----------------------------------------------
    // Registered Callbacks
    // ----------------------------------------------

    LifecycleHandler _communicationReadyHandler;

    LifecycleHandler _runningHandler;

    LifecycleHandler _stoppingHandler;


    // ----------------------------------------------
    // Synchronization
    // ----------------------------------------------

    mutable std::mutex _mutex;

};

} // namespace SilKitSomeIp