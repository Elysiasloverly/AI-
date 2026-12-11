#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "Combat/Visuals/RogueNiagaraMeshVisual.h"
#include "Combat/Visuals/RogueFrozenRevivalBurst.h"
#include "Combat/Visuals/RogueGroundEffectFade.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

void ARogueBossAttackActor::UpdateFrozenRevivalVisuals(float Age)
{
    const auto& S=Payload.Settings;
    const float Progress=FMath::Clamp(Age/FMath::Max(.1f,Payload.ActiveSeconds),0.f,1.f);
    const float Radius=FMath::Max(60.f,S.Radius),Height=FMath::Max(120.f,S.ColumnHeight);
    const float Intro=FMath::SmoothStep(0.f,.38f,Age),Tension=FMath::SmoothStep(.72f,1.f,Progress);
    auto Layer=[&](UStaticMeshComponent* Mesh,FVector Offset,FVector Scale,FRotator Rotation,float Opacity,float Style=-1)
    {
        Mesh->SetVisibility(Mesh->GetStaticMesh()!=nullptr&&Opacity>.002f);
        Mesh->SetRelativeTransform(FTransform(Rotation,Offset,Scale));
        if(auto* Mat=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0)))
        {
            Mat->SetScalarParameterValue(TEXT("EffectAge"),Age);Mat->SetScalarParameterValue(TEXT("Progress"),Progress);
            Mat->SetScalarParameterValue(TEXT("Opacity"),Opacity);Mat->SetScalarParameterValue(TEXT("Flash"),1.f-Intro);
            if(Style>=0)Mat->SetScalarParameterValue(TEXT("Style"),Style);
        }
    };
    Layer(Body,FVector::ZeroVector,FVector(Radius/50.f,Radius/50.f,Height/100.f),FRotator::ZeroRotator,Intro);
    const float EssenceHeight=FMath::Lerp(FMath::Max(300.f,S.FallHeight),Height*.20f,Progress*.6f+Progress*Progress*.4f);
    const float Gem=FMath::Max(.45f,Radius/280.f)*(1.f+.08f*FMath::Sin(Age*5.f)*(1.f-Tension));
    Layer(Trail,FVector(0,0,EssenceHeight),FVector(Gem,Gem,Gem*1.3f),FRotator(0,Age*36.f,0),1.f);
    const float Tail=FMath::Max(220.f,Radius*2.2f)*(1.f+Tension*.7f);
    Layer(Glow,FVector(0,0,EssenceHeight+Tail*.47f),FVector(Gem*.65f,Gem*.65f,Tail/100.f),FRotator(0,Age*12.f,0),.85f);
    Layer(Accent,FVector(0,0,EssenceHeight),FVector(Gem*1.8f,Gem*1.8f,1),FRotator(0,Age*-25.f,0),.7f,1);
    Layer(Warning,FVector(0,0,-Height*.43f+12.f),FVector(Radius/42.f,Radius/42.f,1),FRotator::ZeroRotator,Intro,0);

    if(FrozenShards.IsEmpty()&&FrozenShardMesh)
    {
        for(int32 I=0;I<8;++I)
        {
            auto* Mesh=NewObject<UStaticMeshComponent>(this);Mesh->SetupAttachment(RootComponent);Mesh->SetStaticMesh(FrozenShardMesh);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(false);Mesh->SetCanEverAffectNavigation(false);
            if(FrozenShardMaterial)Mesh->SetMaterial(0,UMaterialInstanceDynamic::Create(FrozenShardMaterial,this));
            Mesh->RegisterComponent();FrozenShards.Add(Mesh);
        }
    }
    for(int32 I=0;I<FrozenShards.Num();++I)
    {
        const float Angle=I*45.f;
        const float Grow=FMath::SmoothStep(I*.025f,.35f+I*.025f,Age);
        const float Shake=Tension*FMath::Sin(Age*21.f+I*2.3f)*1.6f;
        const FVector Offset=FRotator(0,Angle,0).Vector()*Radius*1.02f+FVector(0,0,-Height*.33f+Grow*Height*.04f);
        const float Scale=Radius/50.f*(.12f+(I%3)*.026f)*Grow;
        Layer(FrozenShards[I],Offset,FVector(Scale,Scale,Height/100.f*(.30f+(I%3)*.04f)*Grow),FRotator(12.f+Shake,Angle,7.f),Intro);
    }
}

void ARogueBossAttackActor::RetireFrozenRevivalVisuals()
{
    if(!GetWorld()||GetWorld()->bIsTearingDown||GetNetMode()==NM_DedicatedServer)return;
    const bool Revived=SourceStillValid()&&ServerTime()-Payload.StartServerTime>=Payload.ActiveSeconds-.15f;
    if(FrozenEndingClass)
    {
        FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if(auto* Burst=GetWorld()->SpawnActor<ARogueFrozenRevivalBurst>(FrozenEndingClass,GetActorLocation(),FRotator::ZeroRotator,Params))
            Burst->InitializeBurst(GetActorLocation(),Payload.Settings.Radius,Payload.Settings.ColumnHeight,Revived);
    }
    TArray<USceneComponent*> Shell{Body.Get(),Glow.Get(),Trail.Get(),Accent.Get()};
    for(UStaticMeshComponent* Mesh:FrozenShards)Shell.Add(Mesh);
    ARogueGroundEffectFade::CaptureComponents(GetWorld(),Shell,.22f);
    for (UStaticMeshComponent* Mesh : FrozenShards)
    {
        Mesh->SetVisibility(false);
        URogueNiagaraMeshVisual::Sync(Mesh);
    }
    const TArray<USceneComponent*> Floor{Warning.Get()};
    ARogueGroundEffectFade::CaptureComponents(GetWorld(),Floor,.65f);
}
