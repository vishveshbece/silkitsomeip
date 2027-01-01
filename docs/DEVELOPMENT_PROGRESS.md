# SilKitSomeIp Development Progress

## A. Project Status

- Current phase: 8 - SOME/IP Service Discovery
- Current component: Request/Response and UDP complete
- Current file: `src/api/SomeIpController.cpp`
- Last successful build: Visual Studio Debug build on 2026-12-24
- Last successful test: CTest Debug 8/8; real three-participant SOME/IP request/response passed
- SD codec validation: implementation added; final test build pending verification
- Current blockers: SD, TCP, simulation timers, events subscription lifecycle, and packaging remain

## B. Master Checklist

### Phase 1: Architecture and API

- [x] SOME/IP identifier types
- [x] SOME/IP message and callback types
- [x] Controller configuration
- [x] Public controller interface
- [~] Standalone controller factory
- [x] Local service registration
- [x] Local method registration
- [~] Participant-bound factory
- [~] Transport abstraction
- [~] Transport ownership and shutdown contract
- [~] Structured error handling
- [~] Lifecycle adapter
- [~] Simulation clock abstraction
- [ ] Timer scheduler interface
- [ ] Mock transport architecture tests
- [ ] Lifecycle error and abort contracts
- [ ] Final Phase 1 validation

### Phase 2: SOME/IP Protocol Core

- [x] SOME/IP header representation
- [x] SOME/IP message representation
- [x] Big-endian encoding
- [x] Message decoding
- [x] Length validation
- [x] Basic protocol tests
- [ ] Response/error/notification test coverage
- [ ] Additional malformed-message tests
- [ ] Interface version validation policy
- [ ] Resource and message-size limits
- [ ] Protocol conformance review

### Phase 3: Payload Serialization

- [x] `Serializer.hpp` declaration (present as `src/serialization/serialize.hpp`)
- [x] `Serializer.cpp` implementation
- [x] `Deserializer.hpp`
- [x] `Deserializer.cpp`
- [x] Unsigned integers
- [x] Signed integers
- [x] Boolean values
- [x] Floating-point values
- [x] Strings
- [x] Fixed-length arrays
- [x] Variable-length arrays
- [ ] Structures
- [x] Length prefixes
- [ ] Alignment and padding rules
- [x] Bounds checking
- [ ] Service-specific schemas
- [ ] EngineData serialization
- [x] Serialization unit tests
- [x] CMake integration

### Phase 4: SIL Kit Ethernet Adapter

- [x] Ethernet controller creation
- [x] Ethernet activation
- [x] Basic link-state callback
- [x] Raw Ethernet transmission
- [x] Raw Ethernet reception
- [x] Frame callback forwarding
- [x] EngineECU/GatewayECU Ethernet test
- [x] Transmission acknowledgment callback
- [x] Transmission error reporting
- [~] Safe concurrent callback removal
- [x] Controlled adapter shutdown
- [~] Link-down behavior tests
- [x] Adapter integration tests

### Phase 5: Custom Ethernet Network Simulator

- [x] Simulator interface design
- [x] SIL Kit Network Simulator API integration
- [x] Simulated network registration
- [x] Simulated Ethernet controller implementation
- [x] Controller discovery and removal
- [x] Controller activation/deactivation handling
- [x] Ethernet frame request handling
- [x] Frame event production
- [x] Transmission acknowledgment production
- [~] Ethernet switch
- [x] MAC address learning
- [ ] MAC address aging
- [x] Known-unicast forwarding
- [x] Unknown-unicast flooding
- [x] Broadcast forwarding
- [x] Multicast forwarding
- [x] Frame validation
- [x] Link-state model
- [ ] Network scheduler
- [ ] Transmission delay
- [ ] Bandwidth modeling
- [ ] Queue management
- [ ] Packet loss
- [ ] Fault injection
- [x] Network statistics
- [ ] Simulation-time integration
- [x] Standalone forwarding tests
- [x] SIL Kit integration tests

### Phase 6: Ethernet, IPv4 and UDP Transport

- [x] Ethernet II frame builder
- [x] Ethernet frame parser
- [x] MAC address handling
- [ ] ARP request generation
- [ ] ARP reply handling
- [ ] ARP cache
- [x] IPv4 packet builder
- [x] IPv4 packet parser
- [x] IPv4 header checksum
- [ ] IPv4 addressing and subnet validation
- [x] UDP datagram builder
- [x] UDP datagram parser
- [x] UDP checksum
- [x] Port-based dispatch
- [x] UDP receive callbacks
- [x] Transport endpoint validation
- [x] `SilKitUdpTransport`
- [x] Transport state machine
- [x] Safe transport shutdown
- [x] Participant-bound factory implementation
- [x] Ethernet adapter integration
- [x] UDP communication tests
- [~] Malformed-packet tests

### Phase 7: SOME/IP Client and Server

- [x] Service Manager
- [x] Method Dispatcher
- [x] Request Manager
- [x] Session Manager
- [x] Client ID management
- [x] Session ID allocation
- [x] Request ID correlation
- [x] Pending request registry
- [x] Request transmission
- [x] Incoming request decoding
- [x] Method callback execution
- [x] Response construction
- [x] Response transmission
- [x] Response callback dispatch
- [ ] Request timeout
- [ ] Request cancellation
- [ ] Protocol error responses
- [ ] Service-instance routing
- [~] Multiple concurrent requests
- [x] Request/response integration tests

### Phase 8: SOME/IP Service Discovery

- [~] SOME/IP-SD header
- [~] SD entry encoding/decoding
- [~] SD option encoding/decoding
- [ ] OfferService
- [ ] StopOfferService
- [ ] FindService
- [ ] Service availability callbacks
- [ ] Service instance resolution
- [ ] Endpoint options
- [ ] TTL management
- [ ] Repetition timers
- [ ] Cyclic service offering
- [ ] Multicast communication
- [ ] Discovery state machines
- [ ] Service expiration
- [ ] Discovery integration tests

### Phase 9: Events and Subscriptions

- [ ] Event registration
- [ ] Event group registration
- [ ] Multiple event groups
- [ ] SubscribeEventGroup
- [ ] SubscribeEventGroupAck
- [ ] Subscription rejection handling
- [ ] Subscription lifetime tracking
- [ ] Subscription renewal
- [ ] Subscription expiration
- [ ] StopSubscribeEventGroup
- [ ] Notification construction
- [ ] Notification transmission
- [ ] Notification reception
- [ ] Multiple subscribers
- [ ] Event callback dispatch
- [ ] Event integration tests

### Phase 10: Advanced Networking

- [ ] TCP connection management
- [ ] TCP stream handling
- [ ] SOME/IP over TCP
- [ ] TCP message framing
- [ ] SOME/IP-TP segmentation
- [ ] SOME/IP-TP reassembly
- [ ] Segment timeout handling
- [ ] IPv6 packet handling
- [ ] IPv6 neighbor discovery
- [ ] IPv6 multicast
- [ ] Transport recovery
- [ ] Connection error handling
- [ ] Advanced transport tests

### Phase 11: Simulation Lifecycle and Synchronization

- [ ] Concrete `SilKitClock`
- [ ] Timer scheduler
- [ ] Simulation-time request timeouts
- [ ] Simulation-time SD timers
- [ ] Simulation-time subscription timers
- [ ] Lifecycle callback integration
- [ ] CommunicationReady handling
- [ ] Running-state handling
- [ ] Stopping-state handling
- [ ] Abort/error handling
- [ ] Coordinated shutdown
- [ ] TimeSyncService integration
- [ ] Simulation step callbacks
- [ ] Deterministic network scheduling
- [ ] Callback-draining guarantees
- [ ] Repeatability tests
- [ ] Fault-injection synchronization tests

### Phase 12: Testing, Packaging and Documentation

- [ ] Complete unit test suite
- [ ] Complete integration test suite
- [ ] End-to-end SOME/IP request/response test
- [ ] End-to-end service discovery test
- [ ] End-to-end event subscription test
- [ ] Multiple ECU test
- [ ] Multiple service instance test
- [ ] Malformed packet tests
- [ ] Boundary-value tests
- [ ] Stress tests
- [ ] Concurrency tests
- [ ] Shutdown tests
- [ ] Memory safety tests
- [ ] Packet capture validation
- [ ] Wireshark SOME/IP validation
- [ ] Interoperability with COVESA vsomeip
- [ ] CMake installation
- [ ] CMake package exports
- [ ] Windows DLL deployment
- [ ] PowerShell build script
- [ ] PowerShell run script
- [ ] API documentation
- [ ] Architecture documentation
- [ ] Developer integration guide
- [ ] Runnable examples
- [ ] Final acceptance test

## C. Architecture Decisions

- The library remains external to SIL Kit.
- SOME/IP remains the actual encoded wire protocol.
- SIL Kit RPC is not used.
- SIL Kit Pub/Sub is not used for SOME/IP.
- One ECU application owns one SIL Kit participant and may own multiple SOME/IP controllers.
- The controller owns its transport.
- The Ethernet network simulator remains a separate participant/executable.
- Protocol timers must use simulation time when simulation-time infrastructure is available.
- Strings use a 32-bit big-endian byte-length prefix followed by UTF-8/byte string data.
- Byte arrays use a 32-bit big-endian element/byte-count prefix.
- Raw bytes use `WriteBytes()` and append without a prefix.
- Signed integers use each fixed-width two's-complement representation.
- Floating-point values use IEEE-754 representation and network byte order.
- Ethernet transmission acknowledgments are delivered through the SIL Kit
  `EthernetFrameTransmitEvent` callback.
- Ethernet adapter callback shutdown is terminal and drains active callbacks
  before clearing application handlers and removing SIL Kit registrations.

## D. Completed Files

| File | Purpose | Dependencies | Implementation | Test |
|---|---|---|---|---|
| `src/serialization/serialize.hpp` | Serializer declaration | `SomeIpTypes.hpp`, `SomeIpError.hpp` | Existing declaration inspected | Covered by serialization tests |
| `src/serialization/serialize.cpp` | Fixed-width big-endian payload serialization | C++17, `serialize.hpp` | Complete for declared interface | 8/8 focused checks passed |
| `src/serialization/deserialize.hpp` | Deserializer declaration and cursor contract | `SomeIpTypes.hpp`, `SomeIpError.hpp` | Complete | Covered by deserialization tests |
| `src/serialization/deserialize.cpp` | Fixed-width big-endian payload deserialization | C++17, `deserialize.hpp` | Complete | Round-trip and malformed-input checks passed |
| `tests/serialization_tests.cpp` | Byte-exact serializer tests | Serializer implementation | Complete | `SomeIpSerializationTests` passed |
| `tests/deserialization_tests.cpp` | Round-trip and malformed deserialization tests | Deserializer implementation | Complete | `SomeIpDeserializationTests` passed |
| `CMakeLists.txt` | Builds serializer/deserializer and test targets | CMake 3.16+, existing core library | Updated | All 5 CTest targets passed |
| `src/silkit/silkitethernetadapter.hpp` | Ethernet callback and shutdown contract | SIL Kit Ethernet 5.0.9, public config/error types | Transmission and drain support complete | Engine/Gateway integration passed |
| `src/silkit/silkitethernetadapter.cpp` | Ethernet send/receive, transmit acknowledgments, callback drain | SIL Kit Ethernet 5.0.9 | Complete for the current adapter scope | 60-byte frame and `Transmitted` acknowledgment passed |
| `examples/engineecu/main.cpp` | Engine ECU Ethernet transmitter and acknowledgment test | SIL Kit lifecycle/Ethernet adapter | Updated | Real SIL Kit run passed |
| `network-simulator/EthernetNetworkSimulator.hpp` | Ethernet simulated-network and controller interface | SIL Kit Experimental Network Simulation 5.0.9 | Interface complete; forwarding implementation pending | Header declaration test passed |
| `network-simulator/EthernetNetworkSimulator.cpp` | MAC learning, switching, frame forwarding, acknowledgments | SIL Kit Experimental Network Simulation 5.0.9 | Unit implementation complete; standalone participant pending | `EthernetNetworkSimulatorTests` passed |
| `tests/network_simulator_header_tests.cpp` | Network simulator interface declarations | SIL Kit headers | Complete | `EthernetNetworkSimulatorHeaderTests` passed |
| `tests/network_simulator_tests.cpp` | Mock forwarding and acknowledgment behavior | Network simulator implementation | Complete | `EthernetNetworkSimulatorTests` passed |

## E. Known Limitations

- `WriteUnsigned()` is private and currently accepts only 1, 2, 4, or 8-byte widths.
- The fixed-width signed API intentionally rejects no values because C++ signed conversion follows fixed-width modulo representation.
- AUTOSAR alignment and padding rules are not yet implemented.
- Structures and service-specific schemas are not yet implemented.
- The deserializer is implemented and tested for fixed-width values, strings, and byte arrays.
- Link-down behavior and callback-drain stress tests are not yet fully automated.
- Participant-bound factory, UDP/TCP transport, SOME/IP-SD, and simulation timers remain unfinished.

## F. Next Action

Current phase: 8  
Current component: SOME/IP Service Discovery  
Current file: `src/discovery/SomeIpSdCodec.cpp`

Next action:

1. Rebuild `sd_codec_tests` and verify the SOME/IP-SD codec passes.
2. Integrate `OfferService()`, `StopOfferService()`, and `FindService()` with the codec and UDP transport.
3. Add SD TTL and endpoint resolution tests before proceeding to TCP/events/timers.
