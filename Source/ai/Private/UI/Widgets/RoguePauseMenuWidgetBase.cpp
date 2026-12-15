#include "UI/Widgets/RoguePauseMenuWidgetBase.h"
#include "Audio/RogueMusicSubsystem.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "UI/RogueHUD.h"

#include "RogueMenuWidgetHelpers.h"

void URoguePauseMenuWidgetBase::NativeConstruct()
{
	Super::NativeConstruct();
	URogueMusicSubsystem::BindWidgetButtonSounds(this);
	if (MainMenuButton)
	{
		MainMenuButton->OnClicked.AddUniqueDynamic(this, &ThisClass::RequestReturnToMainMenu);
	}
	if (GetWorld() && GetWorld()->GetNetMode() == NM_ListenServer)
	{
		if (auto* Hint = Cast<UTextBlock>(GetWidgetFromName(TEXT("PauseHint"))))
			Hint->SetText(FText::FromString(TEXT("战斗仍在继续。房主离开将结束本局。")));
	}
}

void URoguePauseMenuWidgetBase::SetOwningRogueHUD(ARogueHUD* InOwningHUD)
{
	OwningRogueHUD = InOwningHUD;
}

void URoguePauseMenuWidgetBase::UpdatePauseView(const FRoguePauseMenuViewData& InViewData)
{
	SetVisibility(RogueMenuWidgetHelpers::GetMenuVisibility(InViewData.bVisible));
	OnPauseViewUpdated(InViewData);
}

void URoguePauseMenuWidgetBase::RequestResumeGame()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestResumeFromPauseMenu();
	}
}

void URoguePauseMenuWidgetBase::RequestOpenSettings()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestOpenSettingsFromPauseMenu();
	}
}

void URoguePauseMenuWidgetBase::RequestReturnToMainMenu()
{
	ARogueHUD* HUD = OwningRogueHUD.Get();
	if (!HUD || !HUD->IsPauseMenuOpen() || !IsVisible()) return;
	if (MainMenuButton) MainMenuButton->SetIsEnabled(false);
	HUD->RequestReturnToMainMenu();
}

void URoguePauseMenuWidgetBase::RequestQuitGame()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestQuitFromPauseMenu();
	}
}
