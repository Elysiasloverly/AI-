#include "Combat/Visuals/RogueFrozenRevivalBurst.h"
#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ARogueFrozenRevivalBurst::ARogueFrozenRevivalBurst()
{
    bReplicates=false;PrimaryActorTick.bCanEverTick=true;SetActorEnableCollision(false);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("BurstRoot")));
    Ring=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThawRing"));Ring->SetupAttachment(RootComponent);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));Ring->SetStaticMesh(Plane.Object);
    Ring->SetCollisionEnabled(ECollisionEnabled::NoCollision);Ring->SetCastShadow(false);Ring->SetCanEverAffectNavigation(false);
}
void ARogueFrozenRevivalBurst::InitializeBurst(const FVector& Center,float Radius,float Height,bool bRevived)
{
    if (GetNetMode()==NM_DedicatedServer) { Destroy();return; }
    SetActorLocation(Center);Size=FMath::Max(60.f,Radius);Tall=FMath::Max(100.f,Height);bAwakened=bRevived;bInitialized=true;
    FVector Ground;
    GroundZ=ARogueBossAttackActor::FindGround(GetWorld(),Center,this,Ground)?float(Ground.Z-Center.Z+12.f):-Tall*.45f;
    Ring->SetRelativeLocation(FVector(0,0,GroundZ));
    if(RingMaterial)
    {
        auto* Mat=UMaterialInstanceDynamic::Create(RingMaterial,this);Mat->SetScalarParameterValue(TEXT("Style"),2);
        Ring->SetMaterial(0,Mat);Materials.Add(Mat);
    }
    for(int32 I=0;I<10&&ShardMesh;++I)
    {
        auto* Mesh=NewObject<UStaticMeshComponent>(this);Mesh->SetupAttachment(RootComponent);Mesh->SetStaticMesh(ShardMesh);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(false);Mesh->SetCanEverAffectNavigation(false);
        if(ShardMaterial)
        {
            auto* Mat=UMaterialInstanceDynamic::Create(ShardMaterial,this);Mesh->SetMaterial(0,Mat);Materials.Add(Mat);
        }
        Mesh->RegisterComponent();Shards.Add(Mesh);
    }
    SetLifeSpan(FMath::Clamp(Duration,.2f,2.f)+.1f);Tick(0);
}
void ARogueFrozenRevivalBurst::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);if(!bInitialized)return;
    Age+=FMath::Max(0.f,DeltaSeconds);
    const float P=FMath::Clamp(Age/FMath::Max(.2f,Duration),0.f,1.f),Travel=1.f-FMath::Pow(1.f-P,3.f);
    const float Fade=FMath::Square(1.f-P);
    Ring->SetRelativeScale3D(FVector(Size/50.f*FMath::Lerp(.65f,bAwakened?2.4f:1.75f,Travel),Size/50.f*FMath::Lerp(.65f,bAwakened?2.4f:1.75f,Travel),1));
    for(int32 I=0;I<Shards.Num();++I)
    {
        const float Yaw=I*137.508f;
        const FVector Direction=FRotator(0,Yaw,0).Vector();
        Shards[I]->SetRelativeLocation(Direction*Size*(.7f+Travel*(bAwakened?1.8f:1.1f))+FVector(0,0,Tall*(.03f+(I%3)*.1f)+Tall*.65f*FMath::Sin(P*PI)-230.f*P*P));
        Shards[I]->SetRelativeRotation(FRotator(P*170.f+I*29.f,Yaw+P*120.f,I*17.f+P*95.f));
        const float Scale=Size/50.f*(.10f+.035f*(I%3))*FMath::Lerp(1.f,.65f,P);
        Shards[I]->SetRelativeScale3D(FVector(Scale,Scale,Scale*1.7f));
    }
    for(UMaterialInstanceDynamic* Mat:Materials)
    {
        Mat->SetScalarParameterValue(TEXT("EffectAge"),Age);Mat->SetScalarParameterValue(TEXT("Progress"),P);
        Mat->SetScalarParameterValue(TEXT("Opacity"),Fade*(bAwakened?1.f:.72f));Mat->SetScalarParameterValue(TEXT("Flash"),FMath::Exp(-P*15.f));
    }
    if(P>=1)Destroy();
}
