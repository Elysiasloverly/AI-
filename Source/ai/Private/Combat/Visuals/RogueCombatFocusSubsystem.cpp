#include "Combat/Visuals/RogueCombatFocusSubsystem.h"
#include "Combat/Visuals/RogueBattleCameraModifier.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/PlayerController.h"

bool URogueCombatFocusSubsystem::DoesSupportWorldType(EWorldType::Type Type) const
{ return Type==EWorldType::Game || Type==EWorldType::PIE; }
bool URogueCombatFocusSubsystem::IsTickable() const
{ return !IsTemplate() && (bSlowing || !ShakeSources.IsEmpty()); }
TStatId URogueCombatFocusSubsystem::GetStatId() const
{ RETURN_QUICK_DECLARE_CYCLE_STAT(URogueCombatFocusSubsystem,STATGROUP_Tickables); }
void URogueCombatFocusSubsystem::RequestSlowMotion(float Scale,float RealSeconds)
{
    UWorld* World=GetWorld();
    if(!World || World->GetNetMode()==NM_Client || !FMath::IsFinite(Scale) || !FMath::IsFinite(RealSeconds))return;
    auto* Settings=World->GetWorldSettings();
    if(!bSlowing) { BaseDilation=Settings->TimeDilation; SlowScale=FMath::Clamp(Scale,.1f,1.f); }
    else SlowScale=FMath::Min(SlowScale,FMath::Clamp(Scale,.1f,1.f));
    bSlowing=true;UntilReal=FMath::Max(UntilReal,double(World->GetRealTimeSeconds())+FMath::Clamp(RealSeconds,.08f,.8f));
    Settings->SetTimeDilation(BaseDilation*SlowScale); Settings->ForceNetUpdate();
}
void URogueCombatFocusSubsystem::SetShakeSource(UObject* Source,bool bActive,float Strength)
{
    if(!Source || GetWorld()->GetNetMode()==NM_DedicatedServer)return;
    const float SafeStrength=FMath::Clamp(Strength,0.f,1.f);
    const float* Existing=ShakeSources.Find(Source);
    if((!bActive && !Existing) || (bActive && Existing && FMath::IsNearlyEqual(*Existing,SafeStrength)))return;
    if(bActive)ShakeSources.FindOrAdd(Source)=SafeStrength;
    else ShakeSources.Remove(Source);
    UpdateLocalShake();
}
void URogueCombatFocusSubsystem::UpdateLocalShake()
{
    float Strength=0;
    for(auto It=ShakeSources.CreateIterator();It;++It)
        if(!It.Key().IsValid())It.RemoveCurrent();else Strength=FMath::Max(Strength,It.Value());
    for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        if(auto* Camera=URogueBattleCameraModifier::ForPlayer(It->Get()))Camera->SetShake(Strength);
}
void URogueCombatFocusSubsystem::Tick(float DeltaTime)
{
    if(bSlowing)
    {
        auto* Settings=GetWorld()->GetWorldSettings();
        const float Remaining=UntilReal-GetWorld()->GetRealTimeSeconds();
        const float Alpha=1.f-FMath::SmoothStep(0.f,.10f,Remaining);
        Settings->SetTimeDilation(BaseDilation*FMath::Lerp(SlowScale,1.f,Alpha));
        Settings->ForceNetUpdate();
        if(Remaining<=0) { Settings->SetTimeDilation(BaseDilation); bSlowing=false; }
    }
    UpdateLocalShake();
}
void URogueCombatFocusSubsystem::Deinitialize()
{
    if(bSlowing && GetWorld() && GetWorld()->GetWorldSettings())GetWorld()->GetWorldSettings()->SetTimeDilation(BaseDilation);
    bSlowing=false;ShakeSources.Empty();UpdateLocalShake();Super::Deinitialize();
}
