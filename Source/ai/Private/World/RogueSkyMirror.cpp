#include "World/RogueSkyMirror.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/RogueEnemy.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/RogueCharacter.h"

ARogueSkyMirror::ARogueSkyMirror()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bAllowTickOnDedicatedServer = false;
    PrimaryActorTick.TickGroup = TG_PostUpdateWork;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    RootComponent->SetMobility(EComponentMobility::Static);
    const auto AddPlane = [this](const TCHAR* Name)
    {
        auto* Component = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Component->SetupAttachment(RootComponent);
        Component->SetMobility(EComponentMobility::Static);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetGenerateOverlapEvents(false);
        Component->SetCastShadow(false);
        Component->SetCanEverAffectNavigation(false);
        Component->SetReceivesDecals(false);
        return Component;
    };
    Sky = AddPlane(TEXT("Dusk"));
    Water = AddPlane(TEXT("LookingGlass"));
    Sky->SetRelativeScale3D(FVector(8400.));
    Water->SetRelativeScale3D(FVector(5800.,5800.,1.));

    // A single level plane for ground projection, movement and decal traces.
    constexpr double HalfWidth = 4800.;
    Floor = CreateDefaultSubobject<UBoxComponent>(TEXT("LakeBed"));
    Floor->SetupAttachment(RootComponent);
    Floor->SetMobility(EComponentMobility::Static);
    Floor->SetRelativeLocation(FVector(0.,0.,-100.));
    Floor->InitBoxExtent(FVector(HalfWidth+500., HalfWidth+500., 100.));
    Floor->SetCollisionProfileName(TEXT("BlockAll"));
    Floor->SetGenerateOverlapEvents(false);
    Floor->SetCanEverAffectNavigation(false);

    // Continuous corners. Camera, visibility traces and projectiles ignore the perimeter.
    for (int32 Index=0; Index<4; ++Index)
    {
        auto* Edge = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("AirWall%d"),Index));
        Edge->SetupAttachment(RootComponent);
        Edge->SetMobility(EComponentMobility::Static);
        const bool bX = (Index<2);
        const double Side = (Index%2==0 ? 1. : -1.) * (HalfWidth+150.);
        Edge->SetRelativeLocation(FVector(bX?Side:0., bX?0.:Side, 2800.));
        Edge->InitBoxExtent(FVector(bX?150.:HalfWidth+300., bX?HalfWidth+300.:150., 3200.));
        Edge->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Edge->SetCollisionObjectType(ECC_WorldStatic);
        Edge->SetCollisionResponseToAllChannels(ECR_Ignore);
        Edge->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
        Edge->SetGenerateOverlapEvents(false);
        Edge->SetCanEverAffectNavigation(false);
        Edge->SetHiddenInGame(true);
    }

    Reflection = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("ReflectedActors"));
    Reflection->SetupAttachment(RootComponent);
    Reflection->bCaptureEveryFrame = false;
    Reflection->bCaptureOnMovement = false;
    Reflection->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    Reflection->CaptureSource = SCS_SceneColorHDR;
    Reflection->ShowFlags.SetAtmosphere(false);
    Reflection->ShowFlags.SetFog(false);
    Reflection->ShowFlags.SetDynamicShadows(false);
    Reflection->ShowFlags.SetPostProcessing(false);
    Reflection->ShowFlags.SetScreenSpaceReflections(false);
    Reflection->ShowFlags.SetMotionBlur(false);
    Reflection->ShowFlags.SetSkyLighting(true);
    Reflection->ShowFlags.SetVolumetricFog(false);
    Reflection->ShowFlags.SetParticles(false);
}

void ARogueSkyMirror::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode()==NM_DedicatedServer || !Water->GetMaterial(0))
    {
        SetActorTickEnabled(false);
        return;
    }
    Surface = Water->CreateDynamicMaterialInstance(0);
    if (!Surface) { SetActorTickEnabled(false); return; }
    auto* Image = NewObject<UTextureRenderTarget2D>(this);
    Image->ClearColor = FLinearColor(0,0,0,1);
    Image->InitCustomFormat(768,432,PF_FloatRGBA,true);
    Reflection->TextureTarget = Image;
    Surface->SetTextureParameterValue(TEXT("Portraits"),Image);
}

void ARogueSkyMirror::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (!PC || !PC->IsLocalController() || !PC->PlayerCameraManager || !Surface) return;
    if (bOpening && Cast<ARogueCharacter>(PC->GetPawn()))
    {
        const bool bLookInput = OpeningAge > 0.f && !PC->GetControlRotation().Equals(OpeningRotation, .05f);
        if (bLookInput || PC->GetPawn()->GetVelocity().SizeSquared2D() > 1.)
        {
            bOpening = false;
        }
        else
        {
            OpeningAge += DeltaSeconds;
            const float Elevation = FMath::SmoothStep(.58f, 2.15f, OpeningAge);
            OpeningRotation = FRotator(FMath::Lerp(-11.5f,-42.f,Elevation), 0., 0.);
            PC->SetControlRotation(OpeningRotation);
            bOpening = OpeningAge < 2.15f;
        }
    }
    FVector Eye;
    FRotator Look;
    PC->GetPlayerViewPoint(Eye,Look);
    int32 Width=0, Height=0;
    PC->GetViewportSize(Width,Height);
    if (Width<=0 || Height<=0 || Eye.Z<=GetActorLocation().Z) return;
    auto* Image = Reflection->TextureTarget.Get();
    const int32 Rows = FMath::Clamp(FMath::RoundToInt(768.f*Height/Width),240,1024);
    if (Image->SizeY!=Rows) Image->ResizeTarget(768,Rows);

    // Reflect the camera in the lake. The material inverts screen V to restore handedness.
    Eye.Z = 2.*GetActorLocation().Z - Eye.Z;
    Reflection->SetWorldLocationAndRotation(Eye, FRotator(-Look.Pitch, Look.Yaw, -Look.Roll));
    Reflection->FOVAngle = PC->PlayerCameraManager->GetFOVAngle();
    Reflection->ShowOnlyActors.Reset();
    static const FName Rings[] = {TEXT("Wake0"),TEXT("Wake1"),TEXT("Wake2"),TEXT("Wake3"),TEXT("Wake4")};
    int32 Slot=0;
    const auto Include = [&](AActor* Actor,float Strength)
    {
        if (Actor->IsHidden()) return;
        Reflection->ShowOnlyActors.Add(Actor);
        if (Slot<UE_ARRAY_COUNT(Rings))
        {
            const FVector At = Actor->GetActorLocation();
            Surface->SetVectorParameterValue(Rings[Slot++], FLinearColor(At.X,At.Y,Strength,1.f));
        }
    };
    for (TActorIterator<ARogueCharacter> It(GetWorld()); It; ++It)
        if (It->IsAlive()) Include(*It,1.f);
    if (!Boss.IsValid() && GetWorld()->GetTimeSeconds() >= NextBossLookup)
    {
        NextBossLookup = GetWorld()->GetTimeSeconds() + .20;
        for (TActorIterator<ARogueEnemy> It(GetWorld()); It; ++It)
        {
            if (It->IsAvailableInPool() || It->IsDead() || !It->IsBoss()) continue;
            Boss = *It;
            break;
        }
    }
    if (Boss.IsValid() && !Boss->IsAvailableInPool() && !Boss->IsDead()) Include(Boss.Get(),1.7f);
    while (Slot<UE_ARRAY_COUNT(Rings))
        Surface->SetVectorParameterValue(Rings[Slot++], FLinearColor::Black);
    const bool bDraw = !Reflection->ShowOnlyActors.IsEmpty();
    Surface->SetScalarParameterValue(TEXT("CaptureOn"),bDraw?1.f:0.f);
    if (bDraw) Reflection->CaptureScene();
}
