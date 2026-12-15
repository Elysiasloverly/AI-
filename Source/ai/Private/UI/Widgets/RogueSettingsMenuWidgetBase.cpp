#include "UI/Widgets/RogueSettingsMenuWidgetBase.h"
#include "Audio/RogueMusicSubsystem.h"
#include "UI/RogueHUD.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

#include "RogueMenuWidgetHelpers.h"

void URogueSettingsMenuWidgetBase::NativeConstruct()
{
	Super::NativeConstruct();
	if (auto* Toggle = Cast<UButton>(GetWidgetFromName(TEXT("Button_FrameRate"))))
		Toggle->OnClicked.AddUniqueDynamic(this, &ThisClass::RequestToggleFrameRate);
	if (auto* Toggle = Cast<UButton>(GetWidgetFromName(TEXT("Button_DamagePerSecond"))))
		Toggle->OnClicked.AddUniqueDynamic(this, &ThisClass::RequestToggleDamagePerSecond);
	if (auto* Toggle = Cast<UButton>(GetWidgetFromName(TEXT("Button_SkillIcons"))))
		Toggle->OnClicked.AddUniqueDynamic(this, &ThisClass::RequestToggleSkillIcons);
	URogueMusicSubsystem::BindWidgetButtonSounds(this);
	if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("Button_MusicMinus"))))
		Button->OnClicked.AddUniqueDynamic(this, &ThisClass::RequestMusicVolumeDown);
	if (auto* Button = Cast<UButton>(GetWidgetFromName(TEXT("Button_MusicPlus"))))
		Button->OnClicked.AddUniqueDynamic(this, &ThisClass::RequestMusicVolumeUp);
}

void URogueSettingsMenuWidgetBase::SetOwningRogueHUD(ARogueHUD* InOwningHUD)
{
	OwningRogueHUD = InOwningHUD;
}

void URogueSettingsMenuWidgetBase::UpdateSettingsView(const FRogueSettingsMenuViewData& InViewData)
{
	SetVisibility(RogueMenuWidgetHelpers::GetMenuVisibility(InViewData.bVisible));
	OnSettingsViewUpdated(InViewData);
	// 蓝图更新原有 0–4 行，其余行使用同一份视图数据。
	for (int32 Index = 5; Index < InViewData.Rows.Num(); ++Index)
	{
		const auto& Row = InViewData.Rows[Index];
		if (auto* Label = Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("Text_Label%d"), Index))))
			Label->SetText(Row.LabelText);
		if (auto* Value = Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("Text_Value%d"), Index))))
			Value->SetText(Row.ValueText);
	}
}

void URogueSettingsMenuWidgetBase::RequestBackToPauseMenu()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestBackFromSettingsMenu();
	}
}

void URogueSettingsMenuWidgetBase::RequestApplySettings()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestApplyFromSettingsMenu();
	}
}

void URogueSettingsMenuWidgetBase::RequestVolumeDown()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestVolumeAdjustFromSettingsMenu(false);
	}
}

void URogueSettingsMenuWidgetBase::RequestVolumeUp()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestVolumeAdjustFromSettingsMenu(true);
	}
}

void URogueSettingsMenuWidgetBase::RequestMusicVolumeDown()
{
	if (ARogueHUD* HUD = OwningRogueHUD.Get()) HUD->RequestMusicVolumeAdjustFromSettingsMenu(false);
}

void URogueSettingsMenuWidgetBase::RequestMusicVolumeUp()
{
	if (ARogueHUD* HUD = OwningRogueHUD.Get()) HUD->RequestMusicVolumeAdjustFromSettingsMenu(true);
}

void URogueSettingsMenuWidgetBase::RequestQualityDown()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestQualityAdjustFromSettingsMenu(false);
	}
}

void URogueSettingsMenuWidgetBase::RequestQualityUp()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestQualityAdjustFromSettingsMenu(true);
	}
}

void URogueSettingsMenuWidgetBase::RequestResolutionDown()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestResolutionAdjustFromSettingsMenu(false);
	}
}

void URogueSettingsMenuWidgetBase::RequestResolutionUp()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestResolutionAdjustFromSettingsMenu(true);
	}
}

void URogueSettingsMenuWidgetBase::RequestFrameLimitDown()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestFrameLimitAdjustFromSettingsMenu(false);
	}
}

void URogueSettingsMenuWidgetBase::RequestFrameLimitUp()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestFrameLimitAdjustFromSettingsMenu(true);
	}
}

void URogueSettingsMenuWidgetBase::RequestToggleDisplayMode()
{
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestToggleDisplayModeFromSettingsMenu();
	}
}

void URogueSettingsMenuWidgetBase::RequestToggleDamagePerSecond()
{
	if (ARogueHUD* HUD = OwningRogueHUD.Get()) HUD->RequestToggleDamagePerSecondFromSettingsMenu();
}

void URogueSettingsMenuWidgetBase::RequestToggleSkillIcons()
{
	if (ARogueHUD* HUD = OwningRogueHUD.Get()) HUD->RequestToggleSkillIconsFromSettingsMenu();
}

void URogueSettingsMenuWidgetBase::RequestToggleFrameRate()
{
	if (ARogueHUD* HUD = OwningRogueHUD.Get()) HUD->RequestToggleFrameRateFromSettingsMenu();
}
