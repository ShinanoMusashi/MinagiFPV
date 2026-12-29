#pragma once
// RadioMaster Zorro, or any EdgeTX/OpenTX radio in USB Joystick mode. macOS only.
// Plain C++ and IOKit, shared by the game and the tools in Tools/remote_*.cpp.
// One worker owns the device. The game thread only reads atomics.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <future>
#include <thread>
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/hid/IOHIDManager.h>

// Right and up are positive. Throttle runs 0..1 and stays where it is left.
struct FMinagiRemoteAxes
{
    float RightX=0, RightY=0, Throttle=0, LeftX=0;
    bool Switch[4]={};      // CH5..CH8, on above the middle
    bool Live=false;
};

#include "MinagiRemoteInput.h"

class FMinagiRemote
{
public:
    FMinagiRemote()=default;
    FMinagiRemote(const FMinagiRemote&)=delete;
    FMinagiRemote& operator=(const FMinagiRemote&)=delete;
    ~FMinagiRemote(){Stop();}

    // Keeps listening, so plugging in or changing USB mode later works.
    void Start()
    {
        if(Worker.joinable())return;
        std::promise<CFRunLoopRef> Ready;
        auto Result=Ready.get_future();
        bRun=true;
        Worker=std::thread([this,&Ready]{Work(Ready);});
        Loop=Result.get();
    }
    void Stop()
    {
        if(!Worker.joinable())return;
        bRun=false;
        CFRunLoopWakeUp(Loop);
        Worker.join();
        CFRelease(Loop);
        Loop=nullptr;
        bLive=false;
    }
    FMinagiRemoteAxes Read() const
    {
        using namespace MinagiRemoteMath;
        FMinagiRemoteAxes A;
        if(!bLive.load(std::memory_order_acquire))return A;
        // EdgeTX default order AETR: aileron, elevator, throttle, rudder.
        A.RightX=Stick(Raw(0));A.RightY=Stick(Raw(1));
        A.Throttle=Lever(Raw(2));A.LeftX=Stick(Raw(3));
        for(int N=0;N<4;++N)A.Switch[N]=Raw(4+N)>1536;
        A.Live=true;
        return A;
    }
    int Raw(int Channel) const {return Channels[Channel].load(std::memory_order_relaxed);}
    uint32_t Buttons() const {return Pressed.load(std::memory_order_relaxed);}   // bit 0 is CH9

    // Generic Desktop 0x30..0x37 are CH1..CH8. Buttons 1..24 are CH9..CH32.
    void Accept(uint32_t Page,uint32_t Usage,int Value)
    {
        if(Page==1&&Usage>=0x30&&Usage<0x38)Channels[Usage-0x30].store(std::clamp(Value,0,2047),std::memory_order_relaxed);
        if(Page==9&&Usage>=1&&Usage<=24)
        {
            const uint32_t Bit=1u<<(Usage-1);
            if(Value)Pressed.fetch_or(Bit,std::memory_order_relaxed);
            else Pressed.fetch_and(~Bit,std::memory_order_relaxed);
        }
    }
    void ResetInputs()
    {
        bLive.store(false,std::memory_order_release);
        for(int I=0;I<8;++I)Channels[I].store((I<4&&I!=2)?1024:0,std::memory_order_relaxed);
        Pressed.store(0,std::memory_order_relaxed);
    }
    void SetLive(bool Value){bLive.store(Value,std::memory_order_release);}

private:
    std::thread Worker;
    CFRunLoopRef Loop=nullptr;
    IOHIDDeviceRef Device=nullptr;     // worker only
    std::atomic<bool> bRun{false}, bLive{false};
    std::atomic<int> Channels[8]={1024,1024,0,1024,0,0,0,0};
    std::atomic<uint32_t> Pressed{0};

    static void Added(void* Context,IOReturn,void*,IOHIDDeviceRef Found)
    {
        auto& Me=*static_cast<FMinagiRemote*>(Context);
        if(Me.Device)return;
        Me.ResetInputs();
        // HID only reports changes. Load the resting positions before going live.
        CFArrayRef List=IOHIDDeviceCopyMatchingElements(Found,nullptr,kIOHIDOptionsTypeNone);
        if(!List)return;
        for(CFIndex N=0;N<CFArrayGetCount(List);++N)
        {
            auto Element=reinterpret_cast<IOHIDElementRef>(const_cast<void*>(CFArrayGetValueAtIndex(List,N)));
            const auto Type=IOHIDElementGetType(Element);
            if(Type!=kIOHIDElementTypeInput_Misc&&Type!=kIOHIDElementTypeInput_Axis&&Type!=kIOHIDElementTypeInput_Button)continue;
            IOHIDValueRef Value=nullptr;
            if(IOHIDDeviceGetValue(Found,Element,&Value)==kIOReturnSuccess&&Value)
                Me.Accept(IOHIDElementGetUsagePage(Element),IOHIDElementGetUsage(Element),int(IOHIDValueGetIntegerValue(Value)));
        }
        CFRelease(List);
        Me.Device=Found;
        Me.SetLive(true);
    }
    static void Removed(void* Context,IOReturn,void*,IOHIDDeviceRef Gone)
    {
        auto& Me=*static_cast<FMinagiRemote*>(Context);
        if(Me.Device!=Gone)return;
        Me.SetLive(false);
        Me.Device=nullptr;
    }
    static void Changed(void* Context,IOReturn,void*,IOHIDValueRef Value)
    {
        auto& Me=*static_cast<FMinagiRemote*>(Context);
        IOHIDElementRef Element=IOHIDValueGetElement(Value);
        if(IOHIDElementGetDevice(Element)!=Me.Device)return;
        Me.Accept(IOHIDElementGetUsagePage(Element),IOHIDElementGetUsage(Element),int(IOHIDValueGetIntegerValue(Value)));
    }
    void Work(std::promise<CFRunLoopRef>& Ready)
    {
        CFRunLoopRef Mine=CFRunLoopGetCurrent();
        IOHIDManagerRef Manager=IOHIDManagerCreate(kCFAllocatorDefault,kIOHIDOptionsTypeNone);
        const int Id[2]={0x1209,0x4f54};
        CFNumberRef Vendor=CFNumberCreate(nullptr,kCFNumberIntType,&Id[0]);
        CFNumberRef Product=CFNumberCreate(nullptr,kCFNumberIntType,&Id[1]);
        const void* Keys[2]={CFSTR(kIOHIDVendorIDKey),CFSTR(kIOHIDProductIDKey)};
        const void* Values[2]={Vendor,Product};
        CFDictionaryRef Match=CFDictionaryCreate(nullptr,Keys,Values,2,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
        IOHIDManagerSetDeviceMatching(Manager,Match);
        IOHIDManagerRegisterDeviceMatchingCallback(Manager,Added,this);
        IOHIDManagerRegisterDeviceRemovalCallback(Manager,Removed,this);
        IOHIDManagerRegisterInputValueCallback(Manager,Changed,this);
        IOHIDManagerScheduleWithRunLoop(Manager,Mine,kCFRunLoopDefaultMode);
        IOHIDManagerOpen(Manager,kIOHIDOptionsTypeNone);
        CFRetain(Mine);
        Ready.set_value(Mine);
        while(bRun)CFRunLoopRunInMode(kCFRunLoopDefaultMode,.1,true);
        IOHIDManagerUnscheduleFromRunLoop(Manager,Mine,kCFRunLoopDefaultMode);
        IOHIDManagerClose(Manager,kIOHIDOptionsTypeNone);
        Device=nullptr;
        CFRelease(Match);CFRelease(Product);CFRelease(Vendor);CFRelease(Manager);
    }
};
