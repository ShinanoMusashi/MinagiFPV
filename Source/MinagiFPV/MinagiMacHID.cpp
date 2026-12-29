#include "MinagiMacHID.h"
#if defined(__APPLE__)
#include "MinagiRemote.h"
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/hid/IOHIDManager.h>
#include <IOKit/hid/IOHIDUsageTables.h>
#include <chrono>
#include <mutex>
#include <atomic>
#include <thread>
#include <vector>
#include <cstring>
#endif

namespace MinagiRX
{
#if defined(__APPLE__)
namespace MacRadio
{
using Clock=std::chrono::steady_clock;
struct FElement
{
    IOHIDElementRef Element=nullptr;
    int Use=0,Order=0,Low=0,High=0;
};
struct FDevice
{
    IOHIDDeviceRef Device=nullptr;
    CFArrayRef Elements=nullptr;
    std::vector<FElement> Axes,Buttons;
    FPacket State;
    // Supplied MinagiRemote decoder. Share the manager with generic HID so a
    // Zorro is seen only once and the thread never reopens the same device.
    std::unique_ptr<FMinagiRemote> Edge;
    uint32_t Ready=0;
};
static int Property(IOHIDDeviceRef D,CFStringRef Name)
{
    const auto V=IOHIDDeviceGetProperty(D,Name);
    int Result=0;
    if(V&&CFGetTypeID(V)==CFNumberGetTypeID())CFNumberGetValue((CFNumberRef)V,kCFNumberIntType,&Result);
    return Result;
}
static int Order(int Page,int Usage)
{
    if(Page==kHIDPage_GenericDesktop)
    {
        // X Y Z Rx Ry Rz Dial Slider, same convention as EdgeTX Classic.
        if(Usage==kHIDUsage_GD_Dial)return 6;
        if(Usage==kHIDUsage_GD_Slider)return 7;
        if(Usage>=0x30&&Usage<=0x35)return Usage-0x30;
        if(Usage>=0x40&&Usage<=0x46)return Usage-0x40+9;
        if(Usage==0x38)return 16;
    }
    if(Page==kHIDPage_Simulation&&Usage>=0xb0&&Usage<=0xc8)return Usage-0xb0+17;
    return -1;
}
static void Number(CFMutableDictionaryRef D,CFStringRef Key,int X)
{
    auto V=CFNumberCreate(nullptr,kCFNumberIntType,&X);
    CFDictionarySetValue(D,Key,V);
    CFRelease(V);
}
static bool ReadValue(IOHIDDeviceRef D,const FElement& E,int& X)
{
    IOHIDValueRef Value=nullptr;
    if(IOHIDDeviceGetValue(D,E.Element,&Value)!=kIOReturnSuccess||!Value)return false;
    if(IOHIDValueGetLength(Value)>CFIndex(sizeof(CFIndex)))return false;
    const CFIndex Data=IOHIDValueGetIntegerValue(Value);
    if(Data<E.Low||Data>E.High)return false;
    X=int(Data);
    return true;
}
}

struct FMacHID::FBackend
{
    IOHIDManagerRef Manager=nullptr;
    std::vector<MacRadio::FDevice> Sources;
    FReceiverList Last{};
    std::mutex Guard;
    MacRadio::Clock::time_point Stamp{};
    uint64_t Serial=0;
    std::atomic<bool> Stop{false};
    std::thread Worker;
    FBackend():Worker([this]{Run();}){}
    ~FBackend(){Stop.store(true);if(Worker.joinable())Worker.join();}
    static void Add(void* Context,IOReturn Result,void*,IOHIDDeviceRef D)
    {
        if(Result==kIOReturnSuccess)static_cast<FBackend*>(Context)->Attach(D);
    }
    static void Remove(void* Context,IOReturn,void*,IOHIDDeviceRef D)
    {
        auto& List=static_cast<FBackend*>(Context)->Sources;
        for(auto I=List.begin();I!=List.end();++I)if(I->Device==D)
        {
            CFRelease(I->Elements);CFRelease(I->Device);List.erase(I);return;
        }
    }
    static void Changed(void* Context,IOReturn Status,void*,IOHIDValueRef Value)
    {
        if(Status!=kIOReturnSuccess||!Value||IOHIDValueGetLength(Value)>CFIndex(sizeof(CFIndex)))return;
        auto Element=IOHIDValueGetElement(Value);
        auto* Me=static_cast<FBackend*>(Context);
        for(auto& Item:Me->Sources)if(Item.Edge&&Item.Device==IOHIDElementGetDevice(Element))
        {
            const auto Page=IOHIDElementGetUsagePage(Element),U=IOHIDElementGetUsage(Element);
            const auto V=IOHIDValueGetIntegerValue(Value);
            if(Page==1&&U>=0x30&&U<=0x37)
            {
                const auto Bit=1u<<(U-0x30);
                if(V<0||V>2047){Item.Ready&=~Bit;return;}
                Item.Ready|=Bit;
            }
            Item.Edge->Accept(Page,U,int(V));
            return;
        }
    }
    void Attach(IOHIDDeviceRef D)
    {
        using namespace MacRadio;
        if(Sources.size()>=8)return;
        for(const auto& Slot:Sources)if(Slot.Device==D)return;
        FDevice Item;
        Item.Device=D;
        Item.Elements=IOHIDDeviceCopyMatchingElements(D,nullptr,kIOHIDOptionsTypeNone);
        if(!Item.Elements)return;
        for(CFIndex I=0;I<CFArrayGetCount(Item.Elements);I++)
        {
            const auto E=(IOHIDElementRef)CFArrayGetValueAtIndex(Item.Elements,I);
            const auto Type=IOHIDElementGetType(E);
            if(Type!=kIOHIDElementTypeInput_Axis&&Type!=kIOHIDElementTypeInput_Misc&&Type!=kIOHIDElementTypeInput_Button)continue;
            if(IOHIDElementIsRelative(E)||IOHIDElementGetReportSize(E)>32)continue;
            const int Page=int(IOHIDElementGetUsagePage(E)),U=int(IOHIDElementGetUsage(E));
            const auto A=IOHIDElementGetLogicalMin(E),B=IOHIDElementGetLogicalMax(E);
            if(B<=A||B>INT32_MAX||A<INT32_MIN)continue;
            const int Rank=Order(Page,U);
            if(Page==kHIDPage_Button&&U>=1&&U<=32)Item.Buttons.push_back({E,U,U,int(A),int(B)});
            else if(Rank>=0&&B-A>=3)Item.Axes.push_back({E,(Page<<16)|U,Rank,int(A),int(B)});
        }
        if(Item.Axes.size()<4){CFRelease(Item.Elements);return;}
        const bool OpenTX=Property(D,CFSTR(kIOHIDVendorIDKey))==0x1209&&
            Property(D,CFSTR(kIOHIDProductIDKey))==0x4f54;
        // In classic EdgeTX the seventh channel is 0x36 and the eighth 0x37.
        // A descriptor reporting "Game Pad" still uses a ratcheted throttle.
        if(OpenTX)for(auto& AX:Item.Axes)if(AX.Use>=0x10030&&AX.Use<=0x10037)AX.Order=AX.Use-0x10030;
        auto Before=[](const FElement& A,const FElement& B)
        {
            if(A.Order!=B.Order)return A.Order<B.Order;
            return IOHIDElementGetCookie(A.Element)<IOHIDElementGetCookie(B.Element);
        };
        std::stable_sort(Item.Axes.begin(),Item.Axes.end(),Before);
        std::stable_sort(Item.Buttons.begin(),Item.Buttons.end(),Before);
        if(Item.Axes.size()>Capacity)Item.Axes.resize(Capacity);
        FPacket& Packet=Item.State;
        Packet.Session=++Serial;
        Packet.Count=int(Item.Axes.size());
        Packet.ButtonCount=Item.Buttons.empty()?0:Item.Buttons.back().Use;
        Packet.Gamepad=!OpenTX&&Property(D,CFSTR(kIOHIDPrimaryUsageKey))==kHIDUsage_GD_GamePad;
        Packet.EdgeTX=OpenTX&&Packet.Count==8&&Packet.ButtonCount<=24;
        for(int I=0;Packet.EdgeTX&&I<8;I++)
        {
            const auto& A=Item.Axes[I];
            Packet.EdgeTX=A.Use==0x10030+I&&A.Low==0&&A.High==2047;
        }
        if(Packet.EdgeTX)
        {
            Item.Edge=std::make_unique<FMinagiRemote>();
            for(const auto& E:Item.Buttons)
            {
                int V=0;
                if(ReadValue(D,E,V))Item.Edge->Accept(9,E.Use,V);
            }
            Item.Edge->SetLive(true);
        }
        CFTypeRef Product=IOHIDDeviceGetProperty(D,CFSTR(kIOHIDProductKey));
        if(!Product||CFGetTypeID(Product)!=CFStringGetTypeID()||
            !CFStringGetCString((CFStringRef)Product,Packet.Name,sizeof(Packet.Name),kCFStringEncodingUTF8))
            std::strcpy(Packet.Name,"USB Joystick");
        for(char& C:Packet.Name)if(static_cast<unsigned char>(C)<32&&C)C=' ';
        uint64_t Key=1469598103934665603ull;
        auto Mix=[&](uint32_t X){Key=(Key^X)*1099511628211ull;};
        Mix(Property(D,CFSTR(kIOHIDVendorIDKey)));Mix(Property(D,CFSTR(kIOHIDProductIDKey)));
        for(const char C:Packet.Name)if(C)Mix(static_cast<unsigned char>(C));
        Mix(Packet.ButtonCount);
        for(int J=0;J<Packet.Count;J++)
        {
            const auto& A=Item.Axes[J];Packet.Usage[J]=A.Use;
            Mix(A.Use);Mix(A.Low);Mix(A.High);
        }
        Packet.Id=(Key&0x0fffffffffffffffull)|0x1000000000000000ull;
        CFRetain(D);
        Sources.push_back(std::move(Item));
    }
    void Poll(bool Open)
    {
        using namespace MacRadio;
        FReceiverList List;
        List.Open=Open;
        for(auto& Item:Sources)
        {
            auto& Packet=Item.State;
            Packet.Good=Packet.Buttons=0;
            if(Item.Edge)
            {
                // Read resting values once and then consume change callbacks.
                // A motionless stick isn't a timeout. Only removal or loss of
                // the worker heartbeat invalidates a healthy connection.
                for(int I=0;I<8;I++)
                {
                    if(!(Item.Ready&(1u<<I)))
                    {
                        int Raw=0;
                        if(ReadValue(Item.Device,Item.Axes[I],Raw))
                        {
                            Item.Edge->Accept(1,0x30+I,Raw);
                            Item.Ready|=1u<<I;
                        }
                    }
                    if(Item.Ready&(1u<<I))Packet.DecodeEdge(I,Item.Edge->Raw(I));
                }
                Packet.Buttons=Item.Edge->Buttons();
                List.Device[List.Count++]=Packet;
                continue;
            }
            for(int I=0;I<Packet.Count;I++)
            {
                int Value=0;
                const auto& E=Item.Axes[I];
                if(ReadValue(Item.Device,E,Value))
                {
                    Packet.Raw[I]=Fraction(Value,E.Low,E.High);
                    Packet.Good|=1u<<I;
                }
            }
            for(const auto& E:Item.Buttons)
            {
                int Value=0;
                if(ReadValue(Item.Device,E,Value)&&Value>E.Low)Packet.Buttons|=1u<<(E.Use-1);
            }
            List.Device[List.Count++]=Packet;
        }
        std::lock_guard<std::mutex> Lock(Guard);
        Last=List;Stamp=Clock::now();
    }
    void Run()
    {
        Manager=IOHIDManagerCreate(nullptr,kIOHIDOptionsTypeNone);
        if(!Manager)return;
        CFMutableArrayRef Match=CFArrayCreateMutable(nullptr,0,&kCFTypeArrayCallBacks);
        auto AddClass=[&](int Page,int Usage)
        {
            auto Dict=CFDictionaryCreateMutable(nullptr,2,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
            MacRadio::Number(Dict,CFSTR(kIOHIDDeviceUsagePageKey),Page);
            MacRadio::Number(Dict,CFSTR(kIOHIDDeviceUsageKey),Usage);
            CFArrayAppendValue(Match,Dict);CFRelease(Dict);
        };
        for(int Use:{4,5,8})AddClass(1,Use);
        for(int Use:{1,2,3,4,5,0x20,0x21})AddClass(2,Use);
        IOHIDManagerSetDeviceMatchingMultiple(Manager,Match);CFRelease(Match);
        IOHIDManagerRegisterDeviceMatchingCallback(Manager,Add,this);
        IOHIDManagerRegisterDeviceRemovalCallback(Manager,Remove,this);
        IOHIDManagerRegisterInputValueCallback(Manager,Changed,this);
        auto RunLoop=CFRunLoopGetCurrent();
        IOHIDManagerScheduleWithRunLoop(Manager,RunLoop,kCFRunLoopDefaultMode);
        // Shared, read-only use. No output reports or exclusive device claim.
        const bool Open=IOHIDManagerOpen(Manager,kIOHIDOptionsTypeNone)==kIOReturnSuccess;
        while(!Stop.load())
        {
            CFRunLoopRunInMode(kCFRunLoopDefaultMode,Sources.empty()?.048:.004,false);
            Poll(Open);
        }
        IOHIDManagerUnscheduleFromRunLoop(Manager,RunLoop,kCFRunLoopDefaultMode);
        IOHIDManagerClose(Manager,kIOHIDOptionsTypeNone);
        while(!Sources.empty())Remove(this,0,nullptr,Sources.back().Device);
        CFRelease(Manager);
    }
};
FMacHID::FMacHID():Backend(new FBackend){}
FMacHID::~FMacHID()=default;
FReceiverList FMacHID::Read()const
{
    std::lock_guard<std::mutex> Lock(Backend->Guard);
    auto Report=Backend->Last;
    Report.Age=std::chrono::duration<double>(MacRadio::Clock::now()-Backend->Stamp).count();
    if(Report.Age>.35)Report.Count=0;
    return Report;
}
#else
struct FMacHID::FBackend {};
FMacHID::FMacHID()=default;
FMacHID::~FMacHID()=default;
FReceiverList FMacHID::Read()const{return {};}
#endif
}
