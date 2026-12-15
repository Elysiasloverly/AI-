#include "UI/Widgets/RogueUpgradeCardWidgetBase.h"
#include "Audio/RogueMusicSubsystem.h"
#include "UI/RogueHUD.h"
#include "Components/Button.h"
#include "UObject/UnrealType.h"

#include "RogueMenuWidgetHelpers.h"

void URogueUpgradeCardWidgetBase::InitializeUpgradeCard(ARogueHUD* InOwningHUD, int32 InUpgradeIndex)
{
	OwningRogueHUD = InOwningHUD;
	UpgradeIndex = InUpgradeIndex;
}

TSharedRef<SWidget> URogueUpgradeCardWidgetBase::RebuildWidget()
{
	// 点击战斗卡片不能把键盘焦点从视口拿走，否则视口会清掉正在按住的方向键。
	// 数字键 1–3 仍由角色的 Enhanced Input 处理。
	Initialize();
	SetIsFocusable(false);
	if (Button_Select)
	{
		// UE 5.5 通过这个属性创建 Slate 按钮，UButton 只在构造阶段提供受保护的 setter。
		const FBoolProperty* Focusable = FindFProperty<FBoolProperty>(UButton::StaticClass(), TEXT("IsFocusable"));
		if (Focusable)
		{
			Focusable->SetPropertyValue_InContainer(Button_Select.Get(), false);
		}
	}
	return Super::RebuildWidget();
}

void URogueUpgradeCardWidgetBase::NativeConstruct()
{
	Super::NativeConstruct();
	URogueMusicSubsystem::BindWidgetButtonSounds(this);

	if (Button_Select != nullptr)
	{
		Button_Select->OnPressed.AddUniqueDynamic(this, &URogueUpgradeCardWidgetBase::HandleSelectButtonPressed);
		Button_Select->OnClicked.RemoveAll(this);
		Button_Select->OnClicked.AddDynamic(this, &URogueUpgradeCardWidgetBase::HandleSelectButtonClicked);
	}
}

void URogueUpgradeCardWidgetBase::UpdateUpgradeCardView(const FRogueUpgradeCardViewData& InViewData)
{
	// 一组候选在同一回执下内容固定。联机等待确认、待选次数变化时只刷新可用性。
	const bool bSameCard = SelectionId.IsValid() && SelectionId == InViewData.SelectionId;
	const bool bEnabledChanged = bCanSelect != InViewData.bCanSelect;
	SelectionId = InViewData.SelectionId;
	bCanSelect = InViewData.bCanSelect;
	if (Button_Select && Button_Select->GetIsEnabled() != bCanSelect) Button_Select->SetIsEnabled(bCanSelect);
	if (!bSameCard) ApplyManagedUpgradeCardView(InViewData);
	else if (bEnabledChanged) RogueMenuWidgetHelpers::SetCardSeal(this, bCanSelect ? 1.f : 0.f);
	OnUpgradeCardViewUpdated(InViewData);
}

void URogueUpgradeCardWidgetBase::RequestSelectUpgrade()
{
	if (!bCanSelect || !SelectionId.IsValid()) return;
	if (ARogueHUD* RogueHUD = OwningRogueHUD.Get())
	{
		RogueHUD->RequestSelectUpgradeFromWidget(UpgradeIndex, SelectionId);
	}
}

void URogueUpgradeCardWidgetBase::HandleSelectButtonPressed()
{
	PressedSelectionId = SelectionId;
}

void URogueUpgradeCardWidgetBase::HandleSelectButtonClicked()
{
	// 按住鼠标时数字键可能已提交并复用了同一个按钮，松开不能接着选下一组。
	if (PressedSelectionId != SelectionId) return;
	PressedSelectionId.Invalidate();
	RequestSelectUpgrade();
}

void URogueUpgradeCardWidgetBase::ApplyManagedUpgradeCardView(const FRogueUpgradeCardViewData& InViewData)
{
    ApplyCardIcon(InViewData.IconType);
    RogueMenuWidgetHelpers::SetCardSeal(this, InViewData.bCanSelect ? 1.f : 0.f);
	RogueMenuWidgetHelpers::SetManagedText(Text_Title, InViewData.TitleText);
	RogueMenuWidgetHelpers::SetManagedText(Text_Desc, InViewData.DescriptionText);
    if (UButton* Button = GetMotionButton()) Button->SetToolTipText(InViewData.DescriptionText);
	RogueMenuWidgetHelpers::SetManagedBorderColor(Border_Card, CardTint);
}
