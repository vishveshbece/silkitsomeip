# SilKitSomeIp

An experimental C++17 library that brings SOME/IP communication to [Vector SIL Kit](https://github.com/vectorgrp/sil-kit) simulations, without modifying SIL Kit.

SIL Kit simulates Ethernet. SilKitSomeIp adds the layers above it (IPv4, UDP and SOME/IP), so a virtual ECU can call a method on another one through a controller-style API.

> **Status:** under active development. Method request/response works in a two-ECU demo. Service discovery is not yet usable.
>
> This is an independent project, not affiliated with or endorsed by Vector, and it has not been tested for AUTOSAR conformance.

## How it works

```mermaid
flowchart TB
    subgraph G[GatewayECU - client]
        GC[SOME/IP controller] --> GT[UDP / IPv4 / Ethernet transport]
    end
    subgraph E[EngineECU - server]
        EC[SOME/IP controller] --> ET[UDP / IPv4 / Ethernet transport]
    end
    GT <--> N[SIL Kit simulated Ethernet]
    ET <--> N
    N -. optional .- S[Custom network simulator]
```

## Features

**Working**

- SOME/IP 16-byte header encoding and decoding, with length validation
- Method request/response with client and session IDs
- UDP, IPv4 and Ethernet II framing over SIL Kit's Ethernet controller
- Payload serializer and deserializer with bounds checking
- Custom Ethernet network simulator: MAC learning, unicast and broadcast forwarding, statistics

**Partial**

- Events: notification send and local dispatch exist, but no subscription is sent over the network
- Service discovery: an SD codec exists, but its encoding does not yet match the specification, its test fails, and the controller does not use it

**Planned**

- Request timeouts
- Configurable remote endpoints and ARP
- SOME/IP-SD
- TCP, SOME/IP-TP and IPv6
- Simulation-time scheduling, delay and fault injection

## Known limitations

- Requests and notifications are sent to `255.255.255.255`, using ports 30501 and 30502. This suits the two-ECU demo only.
- There are no request retries. In the manual demo, start `EngineECU` before `GatewayECU`.
- Method dispatch does not yet distinguish service instances.
- File name capitalisation does not match the include paths, so Linux builds fail.

## Build (Windows)

Requirements: Visual Studio 2022, CMake 3.16 or later, and SIL Kit (developed with 5.0.9).

```powershell
git clone https://github.com/vishveshbece/silkitsomeip.git
cd silkitsomeip
cmake -S . -B Build -DSilKit_DIR="<silkit-install>\lib\cmake\SilKit"
cmake --build Build --config Debug
ctest --test-dir Build -C Debug --output-on-failure
```

## Run the demo

Make sure the SIL Kit DLL is on your `PATH`, then open three terminals and start these in order. The ECUs time out after about 12 seconds, so start them promptly.

```powershell
<silkit-install>\bin\sil-kit-registry.exe
.\Build\Debug\EngineECU.exe
.\Build\Debug\GatewayECU.exe
```

`GatewayECU` sends the payload `10 20 30`, and `EngineECU` echoes it back. Both print `PASSED` on success.

There is also a `run.ps1` script that includes the custom network simulator. Set `$SilKitBin` at the top to your own SIL Kit `bin` folder before running it.

## Minimal usage

```cpp
#include "silkit_someip/SomeIpFactory.hpp"

// participant is an existing SilKit::IParticipant
SilKitSomeIp::SomeIpConfig config;
config.controllerName = "EngineSomeIp";
config.networkName    = "EthernetNetwork";
config.localIpAddress = "192.168.10.10";
config.macAddress     = "02:00:00:00:00:10";
config.localPort      = 30501;
config.clientId       = 0x0100;

auto controller = SilKitSomeIp::CreateController(participant.get(), config);

controller->OfferService(0x1234, 0x0001);
controller->RegisterMethodHandler(0x1234, 0x0001, 0x0001,
    [](const SilKitSomeIp::Request& request) {
        SilKitSomeIp::Response response;
        response.serviceId  = request.serviceId;
        response.methodId   = request.methodId;
        response.clientId   = request.clientId;
        response.sessionId  = request.sessionId;
        response.returnCode = SilKitSomeIp::ReturnCode::Ok;
        response.payload    = request.payload;
        return response;
    });
```

Complete programs are in [`examples/`](examples/).

## Project layout

| Folder | Contents |
|---|---|
| `include/silkit_someip/` | Public API |
| `src/` | Controller, codecs, serialization, SIL Kit adapter, transport |
| `network-simulator/` | Custom Ethernet simulator |
| `examples/` | EngineECU and GatewayECU |
| `tests/` | CTest test programs |
| `docs/` | Development progress |
