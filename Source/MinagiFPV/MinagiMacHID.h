#pragma once
#include "MinagiRadioCore.h"
#include <memory>

namespace MinagiRX
{
// Only the receiver thread touches IOKit. A snapshot is a fixed-size copy,
// no platform ownership, callbacks or synchronous USB I/O on the game thread.
class FMacHID
{
    struct FBackend;
    std::unique_ptr<FBackend> Backend;
public:
    FMacHID();
    ~FMacHID();
    FMacHID(const FMacHID&)=delete;
    FMacHID& operator=(const FMacHID&)=delete;
    FReceiverList Read()const;
};
}
