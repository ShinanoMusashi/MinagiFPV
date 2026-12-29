#pragma once
#include "CoreMinimal.h"

// Simulation units are cm, seconds and degrees. Only the rotating rigid body
// stores angular velocity in radians/sec. Both modes share the swept hull.
enum class EMinagiSurface : uint8
{
    Structure, Tree, Pole, Line, Rock, Gate, Lake
};
enum class EMinagiMove : uint8
{
    None, Roll, Invert, Flip, Level
};
enum class EMinagiPhase : uint8
{
    Fly, Fall, Landed, Water
};

enum class EMinagiHint : uint8
{
    None, Practice, Roll, RollLeft, Flip, Invert, Upright, Inverted, Left, Right, Level, Punch, Rush, Dive, Cruise
};
struct FMinagiSticks
{
    float Forward=0, Right=0, Climb=0, Yaw=0, Tilt=0, Roll=0;
    bool Boost=false;
    EMinagiMove Move=EMinagiMove::None;
};

struct FMinagiAcro
{
    FQuat Aim=FQuat::Identity, StraightFrom=FQuat::Identity, StraightTo=FQuat::Identity;
    FQuat TransitionFrom=FQuat::Identity;
    EMinagiMove Move=EMinagiMove::None;
    float Elapsed=0, Duration=0, Rotation=0;
    float RollRate=0,PitchRate=0,YawRate=0;
    float Lean=0,Release=0,Brake=0;
    bool Punch=false;
};
struct FMinagiFall
{
    EMinagiPhase Phase=EMinagiPhase::Fly;
    EMinagiSurface Material=EMinagiSurface::Structure;
    FQuat Attitude=FQuat::Identity, RestFrom=FQuat::Identity, RestTo=FQuat::Identity;
    FVector Spin=FVector::ZeroVector, First=FVector::ZeroVector;
    float Seconds=0, Stationary=0, Speed=0, NormalSpeed=0, Revolutions=0;
    int Bounces=0;
    bool SoftLanding=false;
    // Wet contact is terminal even with the dry obstacle practice slide on.
    // Stationary tracks elapsed time since the first water contact.
    float Splash=0;
    FVector ImpactVelocity=FVector::ZeroVector;
    FVector Boom=FVector::ZeroVector;
    FQuat EntryView=FQuat::Identity;
    FVector EntryPoint=FVector::ZeroVector,EntryDirection=FVector::ForwardVector;
    bool GroundedWet=false;
    bool Wet() const {return Phase==EMinagiPhase::Water;}
    float ResetDelay() const {return Wet()?4.6f:2.5f;}
    bool Active() const {return Phase!=EMinagiPhase::Fly;}
    bool Stopped() const {return Phase==EMinagiPhase::Landed||Phase==EMinagiPhase::Water;}
};

struct FMinagiPanel
{
    int Page=0,Row=0,Hover=-1,Hold=-1;
    FVector2D Cursor=FVector2D(-1,-1);
    float Repeat=0,SaveTime=0,Confirm=0;
    int PrevDirection=0;
    bool Saved=false;
};
