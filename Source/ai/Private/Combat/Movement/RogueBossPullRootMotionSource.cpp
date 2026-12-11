#include "Combat/Movement/RogueBossPullRootMotionSource.h"
#include "GameFramework/Character.h"

FRootMotionSource* FRogueBossPullRootMotionSource::Clone() const { return new FRogueBossPullRootMotionSource(*this); }
UScriptStruct* FRogueBossPullRootMotionSource::GetScriptStruct() const { return StaticStruct(); }

void FRogueBossPullRootMotionSource::PrepareRootMotion(float SimulationTime,float MovementTickTime,
    const ACharacter& Character,const UCharacterMovementComponent& Movement)
{
    RootMotionParams.Clear();
    if (Duration>SMALL_NUMBER && MovementTickTime>SMALL_NUMBER)
    {
        const float T=FMath::Clamp((GetTime()+SimulationTime)/Duration,0.f,1.f);
        const FVector Desired=FMath::Lerp(StartLocation,TargetLocation,FMath::SmoothStep(0.f,1.f,T));
        RootMotionParams.Set(FTransform((Desired-Character.GetActorLocation())/MovementTickTime));
    }
    SetTime(GetTime()+SimulationTime);
}
