#include "UI/Widgets/RogueUpgradeTreeNodeWidgetBase.h"
#include "Audio/RogueMusicSubsystem.h"
#include "UI/RoguePresentationTheme.h"
#include "Components/Image.h"
#include "Materials/MaterialInterface.h"
#include "Brushes/SlateRoundedBoxBrush.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#if WITH_EDITOR
#include "UObject/ObjectSaveContext.h"
#endif

void URogueUpgradeTreeNodeWidgetBase::NativeConstruct()
{
	Super::NativeConstruct();
	URogueMusicSubsystem::BindWidgetButtonSounds(this);
	if (PurchaseButton != nullptr)
	{
		PurchaseButton->OnClicked.AddUniqueDynamic(this, &URogueUpgradeTreeNodeWidgetBase::HandlePurchaseClicked);
	}
	ApplyViewData();
}

void URogueUpgradeTreeNodeWidgetBase::SetViewData(const FRogueUpgradeTreeNodeViewData& InViewData)
{
	ViewData = InViewData;
	ApplyViewData();
}

void URogueUpgradeTreeNodeWidgetBase::ApplyIcon(UImage* Icon, UBorder* Disc) const
{
	if (!Icon) return;
	UMaterialInterface* Material = PresentationTheme
		? (ViewData.bWeaponIcon ? PresentationTheme->GetWeaponIcon(ViewData.IconType) : PresentationTheme->GetCardIcon(ViewData.IconType))
		: nullptr;
	if (Disc)
	{
		// Pale blade strokes need a dark ground. The meteor illustrations already have a square matte.
		const ERogueUpgradeType Type = ViewData.IconType;
		const bool bBlade = Type == ERogueUpgradeType::FrostBladeCount || Type == ERogueUpgradeType::FrostBladeSize
			|| Type == ERogueUpgradeType::FrostBladeWave || Type == ERogueUpgradeType::FrostBladeWaveCount || Type == ERogueUpgradeType::FrostBladeWaveSize;
		const bool bMeteor = Type == ERogueUpgradeType::RocketCount || Type == ERogueUpgradeType::RocketBlastRadius;
		const FLinearColor Back = FColor::FromHex(bBlade || bMeteor ? TEXT("1F304C") : TEXT("F1E5D7"));
		Disc->SetBrush(FSlateRoundedBoxBrush(Back, bMeteor ? 5.f : (Disc == IconDisc ? 35.f : 88.f), FLinearColor(FColor::FromHex(TEXT("D8AB77"))), 1.f));
		Disc->SetBrushColor(FLinearColor::White);
		Disc->SetVisibility(Material && (Disc == IconDisc || bBlade || bMeteor) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
	if (Material) Icon->SetBrushFromMaterial(Material);
	Icon->SetVisibility(Material ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
}

void URogueUpgradeTreeNodeWidgetBase::ApplyViewData()
{
	ApplyIcon(ArtIcon, IconDisc);
	if (TitleText) TitleText->SetText(ViewData.Title);
	if (DescriptionText) DescriptionText->SetText(ViewData.Description);
	if (CostText) CostText->SetText(ViewData.Cost);
	if (RankText) RankText->SetText(ViewData.Rank);
	if (StateText) StateText->SetText(ViewData.StateLabel);
	if (BonusText) BonusText->SetText(ViewData.Bonus);
	if (PrerequisiteText) PrerequisiteText->SetText(ViewData.Prerequisites);
	// The whole tile opens the inspector, even for locked or completed upgrades.
	if (PurchaseLabel) PurchaseLabel->SetText(FText::FromString(TEXT("查看")));
	ApplyStyle();
	OnViewDataChanged(ViewData);
}

void URogueUpgradeTreeNodeWidgetBase::SetSelected(bool bInSelected)
{
	if (bSelected == bInSelected) return;
	bSelected = bInSelected;
	ApplyStyle();
}

void URogueUpgradeTreeNodeWidgetBase::ApplyStyle()
{
	if (bBlueprintHandlesStateStyle) return;
	FLinearColor Fill = LockedColor;
	const bool bComplete = ViewData.State == ERogueUpgradeTreeNodeState::Maxed;
	const bool bLocked = ViewData.State == ERogueUpgradeTreeNodeState::Locked;
	switch (ViewData.State)
	{
	case ERogueUpgradeTreeNodeState::Available: Fill = AvailableColor; break;
	case ERogueUpgradeTreeNodeState::Unaffordable: Fill = UnaffordableColor; break;
	case ERogueUpgradeTreeNodeState::Unlocked: Fill = UnlockedColor; break;
	case ERogueUpgradeTreeNodeState::Maxed: Fill = CompletedColor; break;
	default: break;
	}
	const FLinearColor Gold = FColor::FromHex(TEXT("FFD694"));
	const FLinearColor Ink = FColor::FromHex(TEXT("342738"));
	const FLinearColor Red = FColor::FromHex(TEXT("9E2737"));
	const FLinearColor Mint = FColor::FromHex(TEXT("96E4D9"));
	const FLinearColor Muted = FColor::FromHex(TEXT("BFC7DF"));
	const FLinearColor Accent = bComplete ? Mint : (ViewData.bCanPurchase ? Gold : Muted);
	const FLinearColor Label = bSelected ? Red : Accent;
	if (StateBorder) StateBorder->SetBrushColor(bSelected ? FLinearColor(FColor::FromHex(TEXT("FFF1D6"))) : Fill);
	if (SelectionFrame) SelectionFrame->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	if (StateMark) StateMark->SetBrushColor(Label);
	if (TitleText) TitleText->SetColorAndOpacity(bSelected ? Ink : (bLocked ? Muted : FLinearColor(FColor::FromHex(TEXT("FFF3E0")))));
	if (StateText) StateText->SetColorAndOpacity(Label);
	if (CostText) CostText->SetColorAndOpacity(bSelected ? Ink : (bLocked ? Muted : Gold));
	if (RankText) RankText->SetColorAndOpacity(Label);
	if (BonusText) BonusText->SetColorAndOpacity(bSelected ? Ink : Muted);
	for (int32 Index = 0; Index < 5; ++Index)
	{
		if (auto* Pip = Cast<UBorder>(GetWidgetFromName(*FString::Printf(TEXT("RankPip%d"), Index))))
		{
			Pip->SetVisibility(ViewData.MaximumRank > 1 && Index < ViewData.MaximumRank ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
			Pip->SetBrushColor(Index < ViewData.CurrentRank ? (bSelected ? Red : Gold)
				: bSelected ? FLinearColor(0.18f, .08f, .05f, .15f) : FLinearColor(1, 1, 1, .15f));
		}
	}
	if (ArtIcon) ArtIcon->SetRenderOpacity(bLocked && !bSelected ? .70f : 1.f);
}

void URogueUpgradeTreeNodeWidgetBase::HandlePurchaseClicked()
{
	OnNodePressed.Broadcast(ViewData.NodeId);
}

FVector2D URogueUpgradeTreeNodeWidgetBase::GetPreferredLayoutSize(FVector2D FallbackSize) const
{
	FVector2D Size = GetDesiredSize();
	FVector2D DesignerSize = SavedDesignerSize;
#if WITH_EDITORONLY_DATA
	if (DesignSizeMode == EDesignPreviewSizeMode::Custom || DesignSizeMode == EDesignPreviewSizeMode::CustomOnScreen)
	{
		DesignerSize = DesignTimeSize;
	}
#endif
	if (DesignerSize.X > 0 && DesignerSize.Y > 0)
	{
		Size.X = FMath::Max(Size.X, DesignerSize.X);
		Size.Y = FMath::Max(Size.Y, DesignerSize.Y);
	}
	if (LayoutSizeOverride.X > 0) Size.X = LayoutSizeOverride.X;
	if (LayoutSizeOverride.Y > 0) Size.Y = LayoutSizeOverride.Y;
	if (!FMath::IsFinite(Size.X) || Size.X <= 0) Size.X = FMath::Max(1.0, FallbackSize.X);
	if (!FMath::IsFinite(Size.Y) || Size.Y <= 0) Size.Y = FMath::Max(1.0, FallbackSize.Y);
	return Size;
}

void URogueUpgradeTreeNodeWidgetBase::CaptureDesignerSize()
{
#if WITH_EDITORONLY_DATA
	SavedDesignerSize = (DesignSizeMode == EDesignPreviewSizeMode::Custom || DesignSizeMode == EDesignPreviewSizeMode::CustomOnScreen)
		? DesignTimeSize : FVector2D::ZeroVector;
#endif
}

#if WITH_EDITOR
void URogueUpgradeTreeNodeWidgetBase::PreSave(FObjectPreSaveContext SaveContext)
{
	CaptureDesignerSize();
	Super::PreSave(SaveContext);
}
#endif
