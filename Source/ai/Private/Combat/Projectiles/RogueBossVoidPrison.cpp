#include "Combat/Projectiles/RogueBossVoidPrison.h"
#include "Audio/RogueMusicSubsystem.h"
#include "Combat/Visuals/RogueNiagaraMeshVisual.h"
#include "Combat/Visuals/RogueBossMonumentLayer.h"
#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "Combat/Visuals/RogueGroundEffectFade.h"
#include "Combat/Movement/RogueBossPullRootMotionSource.h"
#include "Components/BoxComponent.h"
#include "ConvexVolume.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/RogueEnemy.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/RogueGameState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Net/UnrealNetwork.h"
#include "Player/RogueCharacter.h"
#include "Player/RoguePlayerQuery.h"
#include "SceneView.h"
#include "UObject/ConstructorHelpers.h"
#include "World/RogueArenaBoundary.h"

ARogueBossVoidPrison::ARogueBossVoidPrison()
{
    bReplicates=true;bAlwaysRelevant=true;PrimaryActorTick.bCanEverTick=true;
    SetNetUpdateFrequency(10);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("PrisonRoot")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
    WallMesh=Plane.Object;
}

float ARogueBossVoidPrison::ServerTime() const
{
    const auto* State=GetWorld()->GetGameState();
    return State?State->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
}

bool ARogueBossVoidPrison::SourceStillValid() const
{
    const auto* Boss=Cast<ARogueEnemy>(GetOwner());
    if (!HasAuthority() && !Boss) return true; // 大范围实体可能早于远处的 Owner 引用抵达客户端。
    return Boss && !Boss->IsDead() && !Boss->IsAvailableInPool() && Boss->GetPresentationGeneration()==Layout.Generation
        && (!HasAuthority() || (Boss->GetSpawnCycleId()==SourceCycle && Boss->GetCurrentHealth()>0));
}

bool ARogueBossVoidPrison::ContainsPoint(const FVector& Point,float Margin) const
{
    if (Layout.WallEnds.Num()!=6) return false;
    for (int32 Wall=0;Wall<3;++Wall)
    {
        const FVector& A=Layout.WallEnds[Wall*2];
        const FVector Direction=(Layout.WallEnds[Wall*2+1]-A).GetSafeNormal2D();
        FVector Normal=FVector::CrossProduct(Direction,FVector::UpVector);
        if (FVector::DotProduct(Layout.Center-A,Normal)>0) Normal=-Normal;
        if (FVector::DotProduct(Point-A,Normal)>-Margin) return false;
    }
    return true;
}

bool ARogueBossVoidPrison::PlanWalls(ARogueEnemy* Boss,const FRogueBossVoidPrisonSettings& Settings)
{
    ARogueArenaBoundary* Boundary=nullptr;
    for (TActorIterator<ARogueArenaBoundary> It(GetWorld());It;++It)
        if (!It->Loops.IsEmpty()) { Boundary=*It;break; }
    if (!Boundary) return false;
    FBox Bounds(ForceInit);
    for (const auto& Loop:Boundary->Loops)
        if (Loop.bClosed) for (const FVector& P:Loop.Points) Bounds+=Boundary->GetActorTransform().TransformPosition(P);
    if (!Bounds.IsValid) return false;
    const FVector BossPosition=Boss->GetActorLocation();
    const float BossRadius=Boss->GetCapsuleComponent()->GetScaledCapsuleRadius();
    const float Yaw=Boss->GetActorRotation().Yaw;
    for (int32 Size=0;Size<6;++Size)
    {
        const float Radius=FMath::Max(BossRadius+300.f,FMath::Max(500.f,Settings.Radius)*FMath::Pow(.84f,float(Size)));
        for (int32 Shift=0;Shift<=10;++Shift)
        {
            Layout.Center=FMath::Lerp(BossPosition,Bounds.GetCenter(),float(Shift)/10.f);
            Layout.Center.Z=BossPosition.Z-Boss->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
            Layout.WallEnds.Reset();
            bool Valid=true;
            for (int32 I=0;I<3;++I)
            {
                const FVector Normal=FRotator(0,Yaw+I*120.f,0).Vector();
                const FVector Side=FVector::CrossProduct(FVector::UpVector,Normal);
                const FVector Through=Layout.Center+Normal*Radius;
                const FVector Corner=Layout.Center+FRotator(0,Yaw+60.f+I*120.f,0).Vector()*Radius*2.f;
                double Back=0,Ahead=0,CornerDistance=0;
                if (!Boundary->TryGetOuterRayDistance(Corner,Normal,CornerDistance,true)
                    || !Boundary->TryGetOuterRayDistance(Through,-Side,Back,true)
                    || !Boundary->TryGetOuterRayDistance(Through,Side,Ahead,true)) { Valid=false;break; }
                Layout.WallEnds.Add(Through-Side*Back);
                Layout.WallEnds.Add(Through+Side*Ahead);
            }
            if (Valid && ContainsPoint(BossPosition,BossRadius+80.f))
            { Layout.Radius=Radius;return true; }
        }
    }
    Layout.WallEnds.Reset();return false;
}

bool ARogueBossVoidPrison::InitializePrison(ARogueEnemy* Boss,const FRogueBossVoidPrisonSettings& Settings,float WarningSeconds)
{
    if (!HasAuthority() || !IsValid(Boss) || !PlanWalls(Boss,Settings)) return false;
    SetOwner(Boss);SourceCycle=Boss->GetSpawnCycleId();Layout.Generation=Boss->GetPresentationGeneration();
    Layout.Thickness=FMath::Max(10.f,Settings.Thickness);Layout.CollisionHeight=FMath::Max(500.f,Settings.CollisionHeight);
    Layout.WarningSeconds=FMath::Max(.1f,FMath::IsFinite(WarningSeconds)?WarningSeconds:1.5f);
    Layout.StartedAt=ServerTime();Layout.bInitialized=true;
    SetActorLocation(Layout.Center);BuildWalls();
    if (!StartPulls()) { FinishPulls(false);return false; }
    ForceNetUpdate();return true;
}

void ARogueBossVoidPrison::BeginPlay()
{ Super::BeginPlay();if (Layout.bInitialized) BuildWalls(); }
void ARogueBossVoidPrison::OnRep_Layout()
{ if (Layout.bInitialized) { SetActorLocation(Layout.Center);BuildWalls(); } }

void ARogueBossVoidPrison::BuildWalls()
{
    if (bBuilt || Layout.WallEnds.Num()!=6) return;
    bBuilt=true;
    const bool bDrawWalls = FApp::CanEverRender() && GetNetMode() != NM_DedicatedServer;
    if (bDrawWalls)
    {
        if (WallMaterial) CurtainMaterial=UMaterialInstanceDynamic::Create(WallMaterial,this);
        if (FloorMaterial) LineMaterial=UMaterialInstanceDynamic::Create(FloorMaterial,this);
        for (int32 Side = 0; Side < 3; ++Side)
        {
            WallSigils.Add(URogueBossMonumentLayer::CreateLayer(*this, 1));
            CornerSpires.Add(URogueBossMonumentLayer::CreateLayer(*this, 2));
        }
        CenterSeal = URogueBossMonumentLayer::CreateLayer(*this, 1);
    }
    for (int32 Wall=0;Wall<3;++Wall)
    {
        const FVector A=Layout.WallEnds[Wall*2], B=Layout.WallEnds[Wall*2+1];
        const float Length=float(FVector::Dist2D(A,B));
        const FVector Along = (B-A).GetSafeNormal2D();
        const FRotator Heading=Along.Rotation();
        float MinGround=Layout.Center.Z, MaxGround=Layout.Center.Z;
        const int32 Pieces=FMath::Clamp(FMath::CeilToInt(Length/600.f),1,80);
        for (int32 Piece=0;Piece<Pieces;++Piece)
        {
            FVector Point=FMath::Lerp(A,B,(float(Piece)+.5f)/Pieces);
            FVector Ground;
            if (ARogueBossAttackActor::FindGround(GetWorld(),Point+FVector(0,0,600),GetOwner(),Ground)) Point.Z=Ground.Z;
            MinGround=FMath::Min(MinGround,float(Point.Z));MaxGround=FMath::Max(MaxGround,float(Point.Z));
            if (!bDrawWalls || !WallMesh) continue;
            for (int32 Layer=0;Layer<2;++Layer)
            {
                auto* Mesh=NewObject<UStaticMeshComponent>(this);
                Mesh->SetupAttachment(RootComponent);Mesh->SetStaticMesh(WallMesh);
                Mesh->SetMaterial(0,Layer==0?CurtainMaterial.Get():LineMaterial.Get());
                Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetGenerateOverlapEvents(false);
                Mesh->SetCastShadow(false);Mesh->SetCanEverAffectNavigation(false);
                Mesh->SetRelativeLocation(Point-Layout.Center+FVector(0,0,Layer==0?VisualHeight*.5f:10.f));
                Mesh->SetRelativeRotation(FRotator(0,Heading.Yaw,Layer==0?90.f:0.f));
                Mesh->SetRelativeScale3D(FVector((Length/Pieces+2.f)/100.f,(Layer==0?VisualHeight:FloorWidth)/100.f,1));
                Mesh->SetCustomPrimitiveDataFloat(0,Point.Z);
                Mesh->SetCustomPrimitiveDataFloat(1, float(Along.X));
                Mesh->SetCustomPrimitiveDataFloat(2, float(Along.Y));
                Mesh->SetCustomPrimitiveDataFloat(3, float(FVector::DotProduct(Layout.Center, Along)));
                Mesh->SetCustomPrimitiveDataFloat(4, Layout.Radius);
                Mesh->SetVisibility(false);
                Mesh->RegisterComponent();Visuals.Add(Mesh);
            }
        }
        auto* Box=NewObject<UBoxComponent>(this);
        Box->SetupAttachment(RootComponent);
        const float Bottom=MinGround-350.f,Top=MaxGround+Layout.CollisionHeight;
        FVector Mid=(A+B)*.5f;Mid.Z=(Bottom+Top)*.5f;
        Box->SetRelativeLocation(Mid-Layout.Center);Box->SetRelativeRotation(Heading);
        Box->SetBoxExtent(FVector(Length*.5f+Layout.Thickness,Layout.Thickness*.5f,(Top-Bottom)*.5f));
        Box->SetCollisionObjectType(CollisionChannel);Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);Box->SetGenerateOverlapEvents(false);
        Box->SetCanEverAffectNavigation(false);Box->CanCharacterStepUpOn=ECB_No;
        Box->RegisterComponent();Barriers.Add(Box);
    }
}

void ARogueBossVoidPrison::UpdateVisibleWallSegments(float Age)
{
    if (Visuals.IsEmpty() || Age < NextVisualCull) return;
    NextVisualCull = Age + .10f;
    TArray<FConvexVolume, TInlineAllocator<4>> Views;
    if (const auto* Instance = GetGameInstance())
    {
        for (const ULocalPlayer* Player : Instance->GetLocalPlayers())
        {
            FSceneViewProjectionData Projection;
            const auto* ViewportClient = Player ? Player->ViewportClient.Get() : nullptr;
            if (ViewportClient && ViewportClient->Viewport && Player->GetProjectionData(ViewportClient->Viewport, Projection))
                GetViewFrustumBounds(Views.AddDefaulted_GetRef(), Projection.ComputeViewProjectionMatrix(), true);
        }
    }

    for (UStaticMeshComponent* Mesh : Visuals)
    {
        if (!Mesh) continue;
        bool bVisible = Views.IsEmpty();
        for (const FConvexVolume& View : Views)
            bVisible |= View.IntersectBox(Mesh->Bounds.Origin, Mesh->Bounds.BoxExtent + FVector(360));
        if (Mesh->IsVisible() == bVisible) continue;
        Mesh->SetVisibility(bVisible);
        URogueNiagaraMeshVisual::Sync(Mesh);
    }
}

bool ARogueBossVoidPrison::FindLanding(ARogueCharacter* Player,int32 Slot,FVector& Location) const
{
    const auto* Boss=Cast<ARogueEnemy>(GetOwner());
    const auto* Capsule=Player->GetCapsuleComponent();
    const float Radius=Capsule->GetScaledCapsuleRadius(),HalfHeight=Capsule->GetScaledCapsuleHalfHeight();
    const float Minimum=(Boss?Boss->GetCapsuleComponent()->GetScaledCapsuleRadius():100.f)+Radius+140.f;
    for (int32 Attempt=0;Attempt<96;++Attempt)
    {
        const float Yaw=Slot*137.508f+(Attempt%24)*15.f;
        const float Distance=FMath::Min(Layout.Radius*.67f,Minimum+(Attempt/24)*150.f);
        FVector Near=Layout.Center+FRotator(0,Yaw,0).Vector()*Distance;
        FVector Ground;
        if (!ARogueBossAttackActor::FindGround(GetWorld(),Near+FVector(0,0,500),GetOwner(),Ground)) continue;
        FVector Candidate=Ground+FVector(0,0,HalfHeight+3.f);
        if (!ContainsPoint(Candidate,Radius+Layout.Thickness+80.f)) continue;
        bool Reserved=false;
        for (const auto& Pull:Pulls)
            if (FVector::DistSquared2D(Pull.Target,Candidate)<FMath::Square(Radius*2.f+80.f)) { Reserved=true;break; }
        if (Reserved || (Boss && FVector::DistSquared2D(Candidate,Boss->GetActorLocation())<FMath::Square(Minimum))) continue;
        if (GetWorld()->FindTeleportSpot(Player,Candidate,Player->GetActorRotation())) { Location=Candidate;return true; }
    }
    return false;
}

bool ARogueBossVoidPrison::StartPulls()
{
    TArray<ARogueCharacter*,TInlineAllocator<4>> Players;RoguePlayerQuery::CollectAlivePlayers(GetWorld(),Players);
    for (auto* Player:Players)
    {
        FVector Target;
        if (!FindLanding(Player,Pulls.Num(),Target)) return false;
        auto* Movement=Player->GetCharacterMovement();
        auto Motion=MakeShared<FRogueBossPullRootMotionSource>();
        Motion->InstanceName=FName(*FString::Printf(TEXT("VoidPrison_%s"),*GetName()));
        Motion->AccumulateMode=ERootMotionAccumulateMode::Override;Motion->Priority=900;
        Motion->StartLocation=Player->GetActorLocation();Motion->TargetLocation=Target;Motion->Duration=Layout.WarningSeconds;
        Motion->FinishVelocityParams.Mode=ERootMotionFinishVelocityMode::SetVelocity;
        Motion->FinishVelocityParams.SetVelocity=FVector::ZeroVector;
        const uint16 ID=Movement->ApplyRootMotionSource(Motion);
        Pulls.Add({Player,Target,ID});
    }
    return !Pulls.IsEmpty();
}

void ARogueBossVoidPrison::FinishPulls(bool bComplete)
{
    for (const auto& Pull:Pulls)
    {
        auto* Player=Pull.Player.Get();if (!Player) continue;
        Player->GetCharacterMovement()->RemoveRootMotionSourceByID(Pull.RootMotionID);
        if (!bComplete || !Player->IsAlive()) continue;
        // 路上被地形挡住时，结束在提前验证过的落点；先安置玩家，再启用墙体碰撞。
        if (FVector::DistSquared(Player->GetActorLocation(),Pull.Target)>FMath::Square(25.f))
            Player->TeleportTo(Pull.Target,Player->GetActorRotation(),false,false);
        Player->GetCharacterMovement()->StopMovementImmediately();
    }
    Pulls.Reset();
}

void ARogueBossVoidPrison::SetFormed(bool Enable)
{
    bFormed=Enable;
    for (UBoxComponent* Box:Barriers) if (Box) Box->SetCollisionEnabled(Enable?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
}

void ARogueBossVoidPrison::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);if (!Layout.bInitialized) return;
    const auto* State=GetWorld()->GetGameState<ARogueGameState>();
    if (!SourceStillValid() || (State && State->IsGameOver()))
    { Retire();if (HasAuthority()) Destroy();return; }
    const float Age=FMath::Max(0.f,ServerTime()-Layout.StartedAt);
    if (!bFormed && Age>=Layout.WarningSeconds)
    {
        if (HasAuthority()) FinishPulls(true);
        SetFormed(true);
        if (Age-Layout.WarningSeconds<.25f)
            if (auto* Audio=URogueMusicSubsystem::GetAudioSystem(this))
                Audio->PlayEventSound(TEXT("VoidPrison"), .57f, .35f, true);
    }
    if (HasAuthority() && bFormed && ServerTime()>=NextContainmentCheck)
    {
        NextContainmentCheck=ServerTime()+.25f;
        // 复活和中途加入可能出现在原出生点；只召回墙外的存活玩家，不干扰正常贴墙移动。
        TArray<ARogueCharacter*,TInlineAllocator<4>> Players;RoguePlayerQuery::CollectAlivePlayers(GetWorld(),Players);
        for (int32 Index=0;Index<Players.Num();++Index)
        {
            auto* Player=Players[Index];FVector Landing;
            if (!ContainsPoint(Player->GetActorLocation()) && FindLanding(Player,Index,Landing))
            {
                Player->TeleportTo(Landing,Player->GetActorRotation(),false,false);
                Player->GetCharacterMovement()->StopMovementImmediately();Player->ForceNetUpdate();
            }
        }
    }
    UpdateVisibleWallSegments(Age);
    const float Progress=FMath::Clamp(Age/Layout.WarningSeconds,0.f,1.f);
    FVector Camera=FVector::ZeroVector,ViewTarget=Layout.Center;
    if (auto* PC=GetWorld()->GetFirstPlayerController();PC && PC->PlayerCameraManager)
    {
        Camera=PC->PlayerCameraManager->GetCameraLocation();
        if(const APawn* Pawn=PC->GetPawn())ViewTarget=Pawn->GetActorLocation()+FVector(0,0,30);
    }
    const float Shock = FMath::Exp(-FMath::Abs(Age - Layout.WarningSeconds) * 4.2f);
    const float Open = FMath::SmoothStep(.02f, .82f, Progress);
    const float Rise = FMath::SmoothStep(0.f, .50f, Age - Layout.WarningSeconds);
    const FVector Up = FVector::UpVector;
    if (CenterSeal)
    {
        const float Diameter = FMath::Min(Layout.Radius * 1.31f, 2600.f) * (1.15f - .15f * Progress);
        CenterSeal->Draw(Layout.Center + Up * 20.f, FRotator::ZeroRotator, FVector2D(Diameter),
            ERogueMonumentShape::PrisonSeal, FLinearColor::White, Age, Progress,
            FMath::SmoothStep(0.f, .14f, Age) * (1.f - .67f * Rise), Shock);
    }
    for (int32 Side = 0; Side < WallSigils.Num(); ++Side)
    {
        const FVector A = Layout.WallEnds[Side * 2];
        const FVector Along = (Layout.WallEnds[Side * 2 + 1] - A).GetSafeNormal2D();
        const FVector Base = A + Along * FVector::DotProduct(Layout.Center - A, Along);
        const FVector Outward = (Base - Layout.Center).GetSafeNormal2D();
        const float Front = float(FVector::DotProduct(Camera - Base, Outward));
        const bool bInFront = FVector::DotProduct(ViewTarget - Base, Outward) <= 0.;
        const float Visibility = bInFront ? 1.f - .91f * FMath::SmoothStep(-255.f, 45.f, Front) : 1.f;
        if (auto* Sigil = WallSigils[Side].Get())
            Sigil->Draw(Base + Up * VisualHeight * (.40f + .32f * Rise),
                FRotationMatrix::MakeFromXY(Up, Along).Rotator(),
                FVector2D(VisualHeight * (1.07f + .54f * Rise) * (.51f + .49f * Open)),
                ERogueMonumentShape::PrisonMoon, FLinearColor::White, Age, Progress, Visibility * Open, Shock);
        const float Vertex = 1.73205081f * Layout.Radius;
        const FVector Corner = Base + Along * Vertex;
        if (auto* Spire = CornerSpires[Side].Get())
        {
            // If a wall ends early against the arena bounds, skip the missing vertex.
            const bool bOnWall = FVector::DotProduct(Layout.WallEnds[Side * 2 + 1] - Corner, Along) >= -10.;
            const float Height = VisualHeight * (1.1f + 1.27f * Rise);
            Spire->Draw(Corner + Up * Height * .45f, FRotationMatrix::MakeFromXZ(Up, (Camera - Corner).GetSafeNormal2D()).Rotator(),
                FVector2D(Height, VisualHeight * .81f), ERogueMonumentShape::PrisonSpire, FLinearColor::White,
                Age, Progress, bOnWall ? Open * Visibility : 0.f, Shock);
        }
    }
    for (auto* Material:{CurtainMaterial.Get(),LineMaterial.Get()}) if (Material)
    {
        Material->SetScalarParameterValue(TEXT("EffectAge"),Age);
        Material->SetScalarParameterValue(TEXT("Progress"),Progress);
        Material->SetScalarParameterValue(TEXT("Phase"),bFormed?1.f:0.f);
        Material->SetScalarParameterValue(TEXT("WarningSeconds"),Layout.WarningSeconds);
        Material->SetScalarParameterValue(TEXT("VisualHeight"),VisualHeight);
        Material->SetScalarParameterValue(TEXT("FadeRadius"),CameraFadeRadius);
        Material->SetScalarParameterValue(TEXT("WindowOpacity"),OccludedOpacity);
        Material->SetVectorParameterValue(TEXT("CameraPosition"),FLinearColor(Camera.X,Camera.Y,Camera.Z,1));
        Material->SetVectorParameterValue(TEXT("ViewTarget"),FLinearColor(ViewTarget.X,ViewTarget.Y,ViewTarget.Z,1));
    }
}

void ARogueBossVoidPrison::Retire()
{
    if (bRetired) return;bRetired=true;
    FinishPulls(false);SetFormed(false);ARogueGroundEffectFade::CaptureActor(this);
    for (URogueBossMonumentLayer* Sigil : WallSigils) if (Sigil) Sigil->Hide();
    for (URogueBossMonumentLayer* Spire : CornerSpires) if (Spire) Spire->Hide();
    if (CenterSeal) CenterSeal->Hide();
    for (UStaticMeshComponent* Mesh : Visuals)
        if (Mesh)
        {
            Mesh->SetVisibility(false);
            URogueNiagaraMeshVisual::Sync(Mesh);
        }
    SetActorTickEnabled(false);
}
void ARogueBossVoidPrison::EndPlay(const EEndPlayReason::Type Reason)
{ Retire();Super::EndPlay(Reason); }
void ARogueBossVoidPrison::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{ Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ARogueBossVoidPrison,Layout); }
