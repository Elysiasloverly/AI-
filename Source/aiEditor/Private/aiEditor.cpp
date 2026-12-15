#include "Modules/ModuleManager.h"

#include "Application/ThrottleManager.h"
#include "CoreGlobals.h"
#include "Details/RogueBossAttackSettingsCustomization.h"
#include "Editor/EditorEngineDelegates.h"
#include "Engine/World.h"
#include "Enemies/Data/RogueBossAttackSettings.h"
#include "Framework/RogueGameState.h"
#include "HAL/IConsoleManager.h"
#include "PropertyEditorModule.h"
#include "ToolMenus.h"

namespace
{
    TAutoConsoleVariable<int32> CVarKeepPIETicking(
        TEXT("Rogue.PIE.KeepWorldTicking"), 1,
        TEXT("Keep PIE world ticks running during background asset compilation. Read on PIE start."));

    TAutoConsoleVariable<int32> CVarPauseZenStatus(
        TEXT("Rogue.PIE.PauseZenStatus"), 1,
        TEXT("Hide the level editor Zen status poller during the next PIE session. 0 keeps it visible. Zen and DDC stay enabled."));

    const FName StatusBarMenu(TEXT("LevelEditor.StatusBar.ToolBar"));
    // UE 5.9 SLevelEditor::RegisterStatusBarTools uses this exact spelling.
    const FName ZenStatusEntry(TEXT("ZentatusBar"));
    const FName ZenFilterOwner(TEXT("Rogue.PIE.PauseZenStatus"));
}

class FRogueEditorModule : public IModuleInterface
{
public:
    void StartupModule() override
    {
        auto& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
        PropertyEditor.RegisterCustomPropertyTypeLayout(FRogueBossAttackSettings::StaticStruct()->GetFName(),
            FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FRogueBossAttackSettingsCustomization::MakeInstance));

        UE::Editor::PIE::OnPostStarted.AddRaw(this, &FRogueEditorModule::OnPIEStarted);
        UE::Editor::PIE::OnSwitchPIEandSIE.AddRaw(this, &FRogueEditorModule::OnModeChanged);
        UE::Editor::PIE::OnEnd.AddRaw(this, &FRogueEditorModule::OnPIEEnded);
    }

    void ShutdownModule() override
    {
        UE::Editor::PIE::OnPostStarted.RemoveAll(this);
        UE::Editor::PIE::OnSwitchPIEandSIE.RemoveAll(this);
        UE::Editor::PIE::OnEnd.RemoveAll(this);
        RestoreEditor();

        if (auto* PropertyEditor = FModuleManager::GetModulePtr<FPropertyEditorModule>(TEXT("PropertyEditor")))
            PropertyEditor->UnregisterCustomPropertyTypeLayout(FRogueBossAttackSettings::StaticStruct()->GetFName());
    }

private:
    void OnModeChanged(bool bSimulating)
    {
        if (bSimulating) RestoreEditor();
        else OnPIEStarted(false);
    }

    void OnPIEStarted(bool bSimulating)
    {
        if (bSimulating || bWatchingPIE || IsRunningCommandlet()) return;
        bWatchingPIE = true;
        // UE 5.9 AssetCompilingManager requests responsive mode when jobs are pending.
        // EditorEngine::Tick can then skip PIE entirely while the UI still draws frames.
        // Take a balanced exemption, without overwriting the user's Slate CVar.
        bKeepTicking = CVarKeepPIETicking.GetValueOnGameThread() != 0;
        if (bKeepTicking) FSlateThrottleManager::Get().DisableThrottle(true);
        FWorldDelegates::OnWorldTickStart.AddRaw(this, &FRogueEditorModule::MonitorWorldTick);
        UE_LOG(LogTemp, Display, TEXT("[RoguePIE] KeepWorldTicking=%d"), int32(bKeepTicking));

        if (!UToolMenus::IsToolMenuUIEnabled())
            return;

        UToolMenus* Menus = UToolMenus::TryGet();
        UToolMenu* Toolbar = Menus ? Menus->FindMenu(StatusBarMenu) : nullptr;
        const FToolMenuSection* ZenSection = Toolbar ? Toolbar->FindSection(TEXT("Zen")) : nullptr;
        if (!ZenSection || !ZenSection->FindEntry(ZenStatusEntry))
            return;

        // The widget polls local service files on the game thread every 0.2 s.
        // Filter only this entry in memory and leave the cache and user preferences intact.
        bool bRefreshed = false;
        if (CVarPauseZenStatus.GetValueOnGameThread() != 0)
        {
            FCustomizedToolMenu* RuntimeMenu = Menus->AddRuntimeMenuCustomization(StatusBarMenu);
            RuntimeMenu->MenuPermissions.AddDenyListItem(ZenFilterOwner, ZenStatusEntry);
            bZenFilterInstalled = true;
            bRefreshed = Menus->RefreshMenuWidget(StatusBarMenu);
        }

        UE_LOG(LogTemp, Display, TEXT("[RoguePIE] Zen status filter=%d toolbar refreshed=%d"),
            int32(bZenFilterInstalled), int32(bRefreshed));
    }

    void OnPIEEnded(bool)
    {
        RestoreEditor();
    }

    // A frame counter alone cannot distinguish a blocked engine frame from skipped PIE updates.
    struct FTickSample { double Time = 0.0; uint64 Frame = 0; };

    void MonitorWorldTick(UWorld* World, ELevelTick, float)
    {
        if (!World || World->WorldType != EWorldType::PIE) return;
        const auto* State = World->GetGameState<ARogueGameState>();
        if (!State || State->IsGameOver()) return;
        FTickSample& Last = Samples.FindOrAdd(World);
        const double Now = FPlatformTime::Seconds();
        if (Last.Time > 0.0 && Now - Last.Time >= 0.1)
        {
            UE_LOG(LogTemp, Display, TEXT("[RoguePIEGap] Map=%s Wave=%d WallMs=%.1f EngineFrames=%llu Paused=%d"),
                *World->GetMapName(), State->GetCurrentWave(), (Now - Last.Time) * 1000.0,
                static_cast<unsigned long long>(GFrameCounter - Last.Frame), int32(World->IsPaused()));
        }
        Last = {Now, GFrameCounter};
    }

    void RestoreEditor()
    {
        if (!bWatchingPIE) return;
        bWatchingPIE = false;
        FWorldDelegates::OnWorldTickStart.RemoveAll(this);
        Samples.Reset();
        if (bKeepTicking)
        {
            FSlateThrottleManager::Get().DisableThrottle(false);
            bKeepTicking = false;
        }
        UE_LOG(LogTemp, Display, TEXT("[RoguePIE] Released PIE tick guard"));
        if (!bZenFilterInstalled)
            return;

        bZenFilterInstalled = false;
        UToolMenus* Menus = UToolMenus::TryGet();
        FCustomizedToolMenu* RuntimeMenu = Menus ? Menus->FindRuntimeMenuCustomization(StatusBarMenu) : nullptr;
        if (RuntimeMenu && RuntimeMenu->MenuPermissions.RemoveDenyListItem(ZenFilterOwner, ZenStatusEntry)
            && !IsEngineExitRequested() && UToolMenus::IsToolMenuUIEnabled())
            Menus->RefreshMenuWidget(StatusBarMenu);
    }

    TMap<TWeakObjectPtr<UWorld>, FTickSample> Samples;
    bool bWatchingPIE = false;
    bool bKeepTicking = false;
    bool bZenFilterInstalled = false;
};

IMPLEMENT_MODULE(FRogueEditorModule, aiEditor);
