# CONTEXT.md — OpenDDS 3.13 Console Publisher/Subscriber

## Project Overview

This project is a **minimal, console-based OpenDDS 3.13 publisher/subscriber** demo for Windows.
Two separate executables (`publisher.exe` and `subscriber.exe`) communicate over the network
using the **RTPS discovery protocol** (no DCPSInfoRepo needed). The publisher reads lines from
`stdin` and sends each as a DDS message; the subscriber prints every received message to `stdout`.

**Target Platform:** Windows (built with qmake + MSVC or MinGW)
**OpenDDS Version:** 3.13
**Discovery:** RTPS Simple Discovery (peer-to-peer, no central broker)
**Transport:** RTPS-UDP

---

## Directory Structure

```
TASK/
├── IDL/
│   └── Messenger.idl            # DDS data-type definition
├── PUBLISHER/
│   ├── main.cpp                  # Publisher application source
│   ├── publisher.pro             # qmake project file
│   └── generated/                # (created at build time) IDL-generated code
├── SUBSCRIBER/
│   ├── main.cpp                  # Subscriber application source
│   ├── subscriber.pro            # qmake project file
│   └── generated/                # (created at build time) IDL-generated code
├── rtps.ini                      # OpenDDS RTPS configuration file
└── setenv.cmd                    # Sets DDS_ROOT, ACE_ROOT, TAO_ROOT, PATH
```

---

## File-by-File Description

### `IDL/Messenger.idl`

Defines the DDS data type `Messenger::Message` with the following fields:

| Field        | IDL Type | Description                     |
|-------------|----------|---------------------------------|
| `from`       | string   | Sender identity (also the **key**) |
| `subject`    | string   | Subject line                    |
| `subject_id` | long     | Numeric subject identifier      |
| `text`       | string   | The actual message body         |
| `count`      | long     | Message sequence number         |

**Key pragmas:**
- `#pragma DCPS_DATA_TYPE "Messenger::Message"` — Registers this struct as a DDS topic type.
- `#pragma DCPS_DATA_KEY "Messenger::Message from"` — Declares `from` as the instance key
  (DDS uses this for instance lifecycle management).

**Code-generation pipeline** (handled automatically by the `.pro` files):
1. `opendds_idl` → reads `Messenger.idl` → generates `MessengerTypeSupport.idl` + `MessengerTypeSupportImpl.{h,cpp}`
2. `tao_idl` → reads `Messenger.idl` → generates `MessengerC.{h,cpp}`, `MessengerS.{h,cpp}` (CORBA stubs/skeletons)
3. `tao_idl` → reads generated `MessengerTypeSupport.idl` → generates `MessengerTypeSupportC.{h,cpp}`, `MessengerTypeSupportS.{h,cpp}`

---

### `PUBLISHER/main.cpp`

**Purpose:** Interactive console publisher that reads user input and publishes each line as a DDS sample.

**Flow:**
1. Initializes `DomainParticipantFactory` via `TheParticipantFactoryWithArgs(argc, argv)`.
2. Creates a `DomainParticipant` on **domain 42**.
3. Registers the `Messenger::Message` type.
4. Creates a topic named **`"Movie Discussion List"`**.
5. Creates a `Publisher` entity and a `DataWriter`.
6. Narrows the writer to `Messenger::MessageDataWriter`.
7. **Waits up to 60 seconds** for a subscriber to match using a `WaitSet` + `StatusCondition` (monitoring `PUBLICATION_MATCHED_STATUS`). Prints a warning and continues if no subscriber connects.
8. Enters an interactive loop:
   - Prompts with `> `
   - Reads a line from `stdin`
   - Writes it as `message.text` with incrementing `message.count`
   - Typing `quit` or `exit` breaks the loop
9. Cleans up: `delete_contained_entities()` → `delete_participant()` → `TheServiceParticipant->shutdown()`

**Key identifiers used:**
- Domain ID: `42`
- Topic name: `"Movie Discussion List"`
- Message `from` field: `"Console Publisher"`

---

### `SUBSCRIBER/main.cpp`

**Purpose:** Listens for published messages and prints them to the console.

**Architecture:** Uses the **listener callback pattern** (not polling).

**Classes:**
- `DataReaderListenerImpl` — Inherits from `OpenDDS::DCPS::LocalObject<DDS::DataReaderListener>`.
  - `on_data_available()`: Narrows the reader, calls `take_next_sample()`, prints the message fields.
  - All other listener callbacks (`on_requested_deadline_missed`, `on_sample_lost`, etc.) are implemented as empty no-ops.

**Flow:**
1. Initializes `DomainParticipantFactory`.
2. Creates a `DomainParticipant` on **domain 42** (must match publisher).
3. Registers the `Messenger::Message` type.
4. Creates a topic named **`"Movie Discussion List"`** (must match publisher exactly).
5. Creates a `Subscriber` entity.
6. Attaches the `DataReaderListenerImpl` to a new `DataReader`.
7. Prints a banner and blocks on `std::cin.get()` — the subscriber stays alive until the user presses **Enter**.
8. Cleans up the same way as the publisher.

**Important:** The listener's `on_data_available()` callback is invoked on a **DDS internal thread**, not the main thread. The main thread just needs to stay alive (that's what `std::cin.get()` does).

---

### `PUBLISHER/publisher.pro` and `SUBSCRIBER/subscriber.pro`

**Build system:** qmake (`.pro` files).

**Environment variables required** (set by `setenv.cmd`):
- `DDS_ROOT` — OpenDDS installation root
- `ACE_ROOT` — ACE framework root (typically `$DDS_ROOT/ACE_wrappers`)
- `TAO_ROOT` — TAO ORB root (typically `$ACE_ROOT/TAO`)

**Include paths:**
- `$$DDS_ROOT` — for `#include <dds/DCPS/...>` headers
- `$$ACE_ROOT` — for `#include <ace/...>` headers
- `$$TAO_ROOT` and `$$TAO_ROOT/orbsvcs` — for CORBA / TAO headers
- `$$GEN_DIR` (= `$$PWD/generated`) — for IDL-generated headers
- `$$PWD` — for local headers

**Libraries linked:**
| Library | Purpose |
|---------|---------|
| `OpenDDS_Dcps` | Core DDS implementation |
| `OpenDDS_Rtps` | RTPS discovery protocol |
| `OpenDDS_Rtps_Udp` | RTPS UDP transport |
| `TAO_PortableServer` | TAO POA (required by OpenDDS internals) |
| `TAO_AnyTypeCode` | CORBA Any/TypeCode support |
| `TAO` | TAO ORB core |
| `ACE` | ACE framework (networking, threading, etc.) |

**Custom build targets** (IDL code generation):
- `opendds_idl` target: Runs `opendds_idl.exe` from `$DDS_ROOT/bin/`
- `tao_idl_main` target: Runs `tao_idl.exe` on `Messenger.idl`
- `tao_idl_ts` target: Runs `tao_idl.exe` on the generated `MessengerTypeSupport.idl`
- All targets are registered as `QMAKE_EXTRA_TARGETS` with `PRE_TARGETDEPS` to ensure generated code exists before compilation.

**Generated source files compiled into each binary:**
- `MessengerC.cpp`, `MessengerS.cpp` (CORBA stubs/skeletons)
- `MessengerTypeSupportImpl.cpp` (DDS type support implementation)
- `MessengerTypeSupportC.cpp`, `MessengerTypeSupportS.cpp` (type support stubs/skeletons)

---

### `rtps.ini`

RTPS configuration file loaded at runtime via the `-DCPSConfigFile` command-line argument.

```ini
[common]
DCPSGlobalTransportConfig=$file       # Use transports defined in this file
DCPSDefaultDiscovery=DEFAULT_RTPS     # Use RTPS Simple Discovery (no InfoRepo)

[transport/the_rtps_transport]
transport_type=rtps_udp               # RTPS over UDP multicast/unicast
```

**Key design choice:** Using RTPS discovery means no central `DCPSInfoRepo` process is needed.
Both publisher and subscriber discover each other via multicast on the local network.

---

### `setenv.cmd`

Sets environment variables for the build and runtime. **Must be edited** to match the actual
OpenDDS 3.13 installation path on the target machine.

```cmd
set DDS_ROOT=C:\OpenDDS-3.13            # <-- EDIT to your actual path
set ACE_ROOT=%DDS_ROOT%\ACE_wrappers
set TAO_ROOT=%ACE_ROOT%\TAO
set PATH=%DDS_ROOT%\bin;%ACE_ROOT%\bin;%PATH%
```

---

## How to Build and Run

### Prerequisites
- **OpenDDS 3.13** fully built/installed on the machine
- **qmake** (from a Qt installation or standalone)
- **MSVC** or **MinGW** toolchain matching how OpenDDS was built
- The `DDS_ROOT` path in `setenv.cmd` points to the correct location

### Build Steps

```cmd
cd TASK
call setenv.cmd

cd PUBLISHER
qmake publisher.pro
nmake           (or mingw32-make if using MinGW)

cd ..\SUBSCRIBER
qmake subscriber.pro
nmake           (or mingw32-make if using MinGW)
```

### Run Steps (two separate cmd windows)

**Window 1 — Subscriber (start first):**
```cmd
cd TASK
call setenv.cmd
cd SUBSCRIBER
subscriber.exe -DCPSConfigFile ..\rtps.ini
```

**Window 2 — Publisher (start second):**
```cmd
cd TASK
call setenv.cmd
cd PUBLISHER
publisher.exe -DCPSConfigFile ..\rtps.ini
```

The publisher will wait for the subscriber to be discovered (up to 60 seconds),
then prompt for input. Type a message + Enter → it appears in the subscriber window.

---

## Critical Configuration Details

| Parameter | Value | Constraint |
|-----------|-------|------------|
| Domain ID | `42` | Must be identical in publisher and subscriber |
| Topic name | `"Movie Discussion List"` | Must be identical (case-sensitive string match) |
| Type name | Auto-registered (`""`) | Uses default `Messenger::Message` |
| Key field | `from` | Determines DDS instance identity |
| Config file | `rtps.ini` | Passed via `-DCPSConfigFile` at runtime |

---

## DDS Entity Hierarchy (both sides)

```
DomainParticipantFactory
  └── DomainParticipant (domain 42)
        ├── Topic ("Movie Discussion List")
        ├── Publisher (pub side only)
        │     └── DataWriter → MessageDataWriter
        └── Subscriber (sub side only)
              └── DataReader → MessageDataReader
                    └── DataReaderListenerImpl (callback)
```

---

## Key OpenDDS 3.13 API Patterns Used

### Type Registration
```cpp
Messenger::MessageTypeSupport_var ts = new Messenger::MessageTypeSupportImpl;
ts->register_type(participant, "");  // "" = use default type name
```

### Listener Pattern (subscriber)
```cpp
class DataReaderListenerImpl
    : public virtual OpenDDS::DCPS::LocalObject<DDS::DataReaderListener>
```
- `OpenDDS::DCPS::LocalObject<T>` is the correct OpenDDS 3.13 way to implement local DDS interfaces.
  Do **not** use `virtual public DDS::DataReaderListener` directly.

### WaitSet for Publisher Match (publisher)
```cpp
DDS::StatusCondition_var condition = writer->get_statuscondition();
condition->set_enabled_statuses(DDS::PUBLICATION_MATCHED_STATUS);
DDS::WaitSet_var ws = new DDS::WaitSet;
ws->attach_condition(condition);
ws->wait(conditions, timeout);
```

### Reading Samples (subscriber)
```cpp
reader_i->take_next_sample(message, si);  // Takes one sample at a time
if (si.valid_data) { /* process */ }
```

---

## Modification Guide

### To change the message structure:
1. Edit `IDL/Messenger.idl` — add/remove/rename fields in the `Message` struct.
2. Rebuild both projects (IDL code regeneration is automatic via the `.pro` targets).
3. Update `PUBLISHER/main.cpp` to populate the new fields.
4. Update `SUBSCRIBER/main.cpp` `on_data_available()` to print the new fields.

### To change the domain ID:
- Search for `42` in both `main.cpp` files (the first argument to `create_participant`). Change both to the same new value.

### To change the topic name:
- Search for `"Movie Discussion List"` in both `main.cpp` files (the second argument to `create_topic`). Both must match exactly.

### To add QoS settings (e.g., RELIABLE):
```cpp
DDS::DataWriterQos writer_qos;
publisher->get_default_datawriter_qos(writer_qos);
writer_qos.reliability.kind = DDS::RELIABLE_RELIABILITY_QOS;
// Then pass writer_qos instead of DATAWRITER_QOS_DEFAULT
```
Apply matching QoS on both publisher and subscriber sides.

### To add more fields to the console output:
Edit the `std::cout` line inside `on_data_available()` in `SUBSCRIBER/main.cpp`.

### To switch from RTPS to InfoRepo discovery:
1. Replace `rtps.ini` contents with InfoRepo-based config.
2. Start `DCPSInfoRepo` as a separate process before publisher/subscriber.
3. Remove `-lOpenDDS_Rtps` and `-lOpenDDS_Rtps_Udp` from the `.pro` files (if desired).
4. Add `-lOpenDDS_Tcp` for TCP transport.

---

## Troubleshooting

| Symptom | Likely Cause | Fix |
|---------|-------------|-----|
| `create_participant failed` | Missing `-DCPSConfigFile rtps.ini` argument | Add the argument to the command line |
| `opendds_idl.exe not found` | `setenv.cmd` not run, or `DDS_ROOT` path wrong | Run `setenv.cmd` and verify the path |
| Publisher says "No subscriber matched" | Subscriber not started, firewall blocking multicast, or different domain IDs | Start subscriber first; check firewall; verify domain ID = 42 on both sides |
| Linker error: unresolved `OpenDDS_Rtps` | Library not found in `$DDS_ROOT/lib` | Verify OpenDDS was built with RTPS support; check lib directory |
| Runtime error loading RTPS | `OpenDDS_Rtps.dll` not in PATH | Ensure `%DDS_ROOT%\bin` is in PATH (setenv.cmd handles this) |
| Messages not arriving | QoS mismatch between publisher/subscriber | Both use `DEFAULT` QoS in this project, so this shouldn't happen unless modified |
