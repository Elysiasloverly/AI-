#include "Combat/Visuals/RogueNiagaraStroke.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

void FRogueNiagaraStroke::Bind(UNiagaraComponent& Component, const FVector& Axis, float Speed,
                               float Duration, float Scale, FLinearColor Tint)
{
    UWorld* World = Component.GetWorld();
    Component.SetAsset(System);
    if (!Instance || Instance->GetOuter() != &Component || Instance->Parent != Artwork)
    {
        Instance = UMaterialInstanceDynamic::Create(Artwork, &Component);
    }

    // The game clock and the projectile both respect pause and time dilation. Restart on every pool checkout.
    Instance->SetScalarParameterValue(TEXT("EffectTime"), float(World->GetTimeSeconds()));
    Instance->SetVectorParameterValue(TEXT("EffectState"), FLinearColor(Speed, Duration, Size.X, Size.Y));
    Instance->SetVectorParameterValue(TEXT("Tint"), Tint);
    Component.SetVariableMaterial(TEXT("User.Presentation"), Instance);
    Component.SetVariableVec2(TEXT("User.PlaneSize"), Size * Scale);

    FRotator View(-55.f, 0.f, 0.f);
    if (const APlayerController* PC = World->GetFirstPlayerController())
    {
        FVector Eye;
        PC->GetPlayerViewPoint(Eye, View);
    }
    const FVector Normal = -View.Vector();
    const FVector Right = FRotationMatrix(View).GetUnitAxis(EAxis::Y);
    const FVector Along = Axis.IsNearlyZero() ? Right : Axis;
    Component.SetWorldRotation(FRotationMatrix::MakeFromXZ(Along, Normal).Rotator());
}

FRotator FRogueNiagaraStroke::AlongView(const USceneComponent& Parent, const FVector& Direction)
{
    FRotator View(-55.f, 0.f, 0.f);
    if (const APlayerController* PC = Parent.GetWorld()->GetFirstPlayerController())
    {
        FVector Eye;
        PC->GetPlayerViewPoint(Eye, View);
    }
    return FRotationMatrix::MakeFromXZ(Direction, -View.Vector()).Rotator();
}

void FRogueNiagaraStroke::Draw(USceneComponent& Parent, const FVector& Center, const FRotator& Rotation,
                               const FVector2D& Canvas, const FLinearColor& State, bool bPinned, bool bRestart)
{
    AActor* Owner = Parent.GetOwner();
    if (!IsConfigured() || !Owner || !FApp::CanEverRender() || Owner->GetNetMode() == NM_DedicatedServer) return;
    if (!Layer || Layer->GetOwner() != Owner)
    {
        Layer = NewObject<UNiagaraComponent>(Owner);
        Layer->SetupAttachment(&Parent);
        Layer->SetAbsolute(bPinned, bPinned, true);
        Layer->SetAutoActivate(false);
        Layer->SetCastShadow(false);
        Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Layer->SetCanEverAffectNavigation(false);
        Layer->SetAsset(System);
        Layer->RegisterComponent();
        Instance = UMaterialInstanceDynamic::Create(Artwork, Layer);
        Layer->SetVariableMaterial(TEXT("User.Presentation"), Instance);
        bRestart = true;
    }
    bRestart |= !Layer->IsActive();
    Layer->SetWorldLocationAndRotation(Center, Rotation);
    if (bRestart || !LastCanvas.Equals(Canvas, .01))
    {
        LastCanvas = Canvas;
        Layer->SetVariableVec2(TEXT("User.PlaneSize"), Canvas);
    }
    if (bRestart || !LastState.Equals(State))
    {
        LastState = State;
        Instance->SetVectorParameterValue(TEXT("EffectState"), State);
    }
    if (bRestart)
    {
        const float Born = float(Parent.GetWorld()->GetTimeSeconds());
        Instance->SetScalarParameterValue(TEXT("EffectTime"), Born);
        Instance->SetVectorParameterValue(TEXT("Tint"), FLinearColor(1.f, 1.f, 1.f, Born));
        Layer->Activate(true);
    }
}

void FRogueNiagaraStroke::Hide()
{
    if (Layer && Layer->IsActive()) Layer->DeactivateImmediate();
}
