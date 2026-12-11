#include "Combat/Visuals/RogueBattleCameraModifier.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraTypes.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

URogueBattleCameraModifier::URogueBattleCameraModifier()
{ Priority=180; AlphaInTime=AlphaOutTime=0; bExclusive=false; bDisabled=true; }
URogueBattleCameraModifier* URogueBattleCameraModifier::ForPlayer(APlayerController* Player)
{
    if (!Player || !Player->IsLocalController() || !Player->PlayerCameraManager) return nullptr;
    auto* Manager=Player->PlayerCameraManager.Get();
    auto* Effect=Cast<URogueBattleCameraModifier>(Manager->FindCameraModifierByClass(StaticClass()));
    return Effect ? Effect : Cast<URogueBattleCameraModifier>(Manager->AddNewCameraModifier(StaticClass()));
}
void URogueBattleCameraModifier::PlayDodge(float Seconds,float Darkness)
{
    const double Now=GetWorld()->GetRealTimeSeconds();
    DodgeStarted=Now; DodgeUntil=Now+FMath::Clamp(Seconds,.1f,1.f);
    DimStrength=FMath::Clamp(Darkness,0.f,.7f); LastReal=Now; EnableModifier();
}
void URogueBattleCameraModifier::SetShake(float Strength)
{ ShakeTarget=FMath::Clamp(Strength,0.f,1.f); if(ShakeTarget>0) EnableModifier(); }
bool URogueBattleCameraModifier::ModifyCamera(float DeltaTime,FMinimalViewInfo& POV)
{
    const double Now=GetWorld()->GetRealTimeSeconds();
    const float Dt=FMath::Clamp(float(Now-LastReal),0.f,.1f); LastReal=Now;
    Shake=FMath::FInterpTo(Shake,ShakeTarget,Dt,ShakeTarget>Shake?9.f:6.f);
    if(Shake>.001f)
    {
        // 使用连续的低幅波形，没有随机跳帧，也不累积到下一帧控制旋转。
        POV.Location += FVector(FMath::Sin(Now*33),FMath::Sin(Now*41+.7),FMath::Sin(Now*27+1.4))*Shake*2.2f;
        POV.Rotation.Pitch += .16f*Shake*FMath::Sin(Now*31);
        POV.Rotation.Roll += .12f*Shake*FMath::Sin(Now*37);
    }
    if(Now<DodgeUntil)
    {
        const float FadeIn=FMath::SmoothStep(0.f,.035f,float(Now-DodgeStarted));
        const float FadeOut=FMath::SmoothStep(0.f,.18f,float(DodgeUntil-Now));
        const float Dim=DimStrength*FadeIn*FadeOut;
        FPostProcessSettings PP;
        PP.bOverride_ColorGain=true;
        PP.ColorGain=FVector4(1.f-Dim,1.f-Dim*.90f,1.f-Dim*.72f,1.f);
        PP.bOverride_VignetteIntensity=true;
        PP.VignetteIntensity=.25f+Dim*.55f;
        // CameraModifier 的后处理写入独立混合缓存，不替换场景原有曝光与调色。
        if(CameraOwner)CameraOwner->AddCachedPPBlend(PP,1.f,VTBlendOrder_Override);
    }
    if(Now>=DodgeUntil && Shake<.001f && ShakeTarget<=0) DisableModifier(true);
    return false;
}
