#include "UI/RogueHUD.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
constexpr const TCHAR* FrameRateSection = TEXT("/Script/ai.RogueRuntimeSettings");

class SRogueFrameMeter final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SRogueFrameMeter) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&)
    {
        SetVisibility(EVisibility::HitTestInvisible);
        const FSlateBrush* Solid = FCoreStyle::Get().GetBrush("WhiteBrush");
        Start = FPlatformTime::Seconds();
        FirstFrame = GFrameCounter;
        ChildSlot.HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 16, 20, 0)
        [
            SNew(SBorder).BorderImage(Solid).BorderBackgroundColor(FLinearColor(.63f,.38f,.15f,.86f)).Padding(1)
            [
                SNew(SBorder).BorderImage(Solid).BorderBackgroundColor(FLinearColor(.022f,.014f,.048f,.98f))
                .Padding(FMargin(11,4)).HAlign(HAlign_Center)
                [
                    SNew(SBox).MinDesiredWidth(76.f).HAlign(HAlign_Center)
                    [
                        SAssignNew(Counter, STextBlock)
                        .Text(FText::FromString(TEXT("— FPS")))
                        .Font(FCoreStyle::GetDefaultFontStyle("Bold",15))
                        .ColorAndOpacity(FLinearColor(1.f,.88f,.65f))
                    ]
                ]
            ]
        ];
    }

    virtual void Tick(const FGeometry& Geometry, const double Time, const float Delta) override
    {
        SCompoundWidget::Tick(Geometry,Time,Delta);
        // One window per player. Wall time stays meaningful under pause, hit stop and slow motion.
        const double Now = FPlatformTime::Seconds();
        const double Elapsed = Now - Start;
        if (Elapsed < .25 || GFrameCounter == FirstFrame) return;
        const int32 Value = FMath::RoundToInt(double(GFrameCounter - FirstFrame) / Elapsed);
        Counter->SetText(FText::FromString(FString::Printf(TEXT("%d FPS"), Value)));
        Start = Now;
        FirstFrame = GFrameCounter;
    }
private:
    TSharedPtr<STextBlock> Counter;
    double Start = 0;
    uint64 FirstFrame = 0;
};
}

void ARogueHUD::RemoveFrameRateOverlay()
{
    if (FrameRateOverlay && FrameRateViewport.IsValid())
    {
        if (FrameRatePlayer.IsValid())
            FrameRateViewport->RemoveViewportWidgetForPlayer(FrameRatePlayer.Get(), FrameRateOverlay.ToSharedRef());
        else
            FrameRateViewport->RemoveViewportWidgetContent(FrameRateOverlay.ToSharedRef());
    }
    FrameRateOverlay.Reset();
    FrameRateViewport.Reset();
    FrameRatePlayer.Reset();
}

void ARogueHUD::SyncFrameRateOverlay()
{
    if (GConfig) GConfig->GetBool(FrameRateSection,TEXT("ShowFrameRate"),bShowFrameRate,GGameUserSettingsIni);
    if (!bShowFrameRate) { RemoveFrameRateOverlay(); return; }
    APlayerController* LocalController = GetOwningPlayerController();
    ULocalPlayer* Player = LocalController ? LocalController->GetLocalPlayer() : nullptr;
    UGameViewportClient* Viewport = Player ? Player->ViewportClient.Get() : nullptr;
    if (!Viewport || FrameRateOverlay) return;
    FrameRateOverlay = SNew(SRogueFrameMeter);
    FrameRateViewport = Viewport;
    if (!GetGameInstance() || GetGameInstance()->GetNumLocalPlayers() <= 1)
    {
        // The pause shade and settings menu are viewport overlays, above the player layer.
        Viewport->AddViewportWidgetContent(FrameRateOverlay.ToSharedRef(), 500);
    }
    else
    {
        FrameRatePlayer = Player;
        Viewport->AddViewportWidgetForPlayer(Player, FrameRateOverlay.ToSharedRef(), 500);
    }
}

void ARogueHUD::RequestToggleFrameRateFromSettingsMenu()
{
    bShowFrameRate = !bShowFrameRate;
    if (GConfig)
    {
        GConfig->SetBool(FrameRateSection, TEXT("ShowFrameRate"), bShowFrameRate, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    SyncFrameRateOverlay();
    UpdateSettingsWidget();
}
