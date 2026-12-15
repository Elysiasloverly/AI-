#include "UI/Widgets/RogueUpgradeTreeWidgetBase.h"
#include "Audio/RogueMusicSubsystem.h"
#include "Framework/RogueGameBalanceAsset.h"
#include "UI/Widgets/RogueUpgradeTreeLayout.h"
#include "UI/Widgets/RogueUpgradeTreePaintSpace.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Engine/LocalPlayer.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Progression/Meta/RogueProgressionSubsystem.h"
#include "Progression/Meta/RogueUpgradeTreeDefinition.h"
#include "Rendering/DrawElements.h"
#include "UI/RogueHUD.h"

void URogueUpgradeTreeWidgetBase::SetOwningRogueHUD(ARogueHUD* InOwningHUD)
{
	OwningRogueHUD = InOwningHUD;
}

void URogueUpgradeTreeWidgetBase::NativeConstruct()
{
	Super::NativeConstruct();
	URogueMusicSubsystem::BindWidgetButtonSounds(this);
	SetIsFocusable(true);
	if (ConfirmButton)
	{
		ConfirmButton->OnPressed.AddUniqueDynamic(this, &URogueUpgradeTreeWidgetBase::BeginConfirmation);
		ConfirmButton->OnClicked.AddUniqueDynamic(this, &URogueUpgradeTreeWidgetBase::FinishConfirmation);
	}
	if (JumpButton) JumpButton->OnClicked.AddUniqueDynamic(this, &URogueUpgradeTreeWidgetBase::JumpToPrerequisite);
	if (WeaponsTabButton != nullptr) WeaponsTabButton->OnClicked.AddUniqueDynamic(this, &URogueUpgradeTreeWidgetBase::ShowWeaponTree);
	if (AttributesTabButton != nullptr) AttributesTabButton->OnClicked.AddUniqueDynamic(this, &URogueUpgradeTreeWidgetBase::ShowAttributeTree);
	if (CloseButton != nullptr) CloseButton->OnClicked.AddUniqueDynamic(this, &URogueUpgradeTreeWidgetBase::CloseTree);
	if (PreviousPageButton != nullptr) PreviousPageButton->OnClicked.AddUniqueDynamic(this, &URogueUpgradeTreeWidgetBase::PreviousPage);
	if (NextPageButton != nullptr) NextPageButton->OnClicked.AddUniqueDynamic(this, &URogueUpgradeTreeWidgetBase::NextPage);
	RefreshTree();
	if (TreeScrollBox != nullptr) TreeScrollBox->ScrollToStart();
}

void URogueUpgradeTreeWidgetBase::NativeDestruct()
{
	if (URogueProgressionSubsystem* LocalProgression = Progression.Get())
	{
		LocalProgression->OnProgressionChanged.RemoveDynamic(this, &URogueUpgradeTreeWidgetBase::HandleProgressionChanged);
	}
	Progression.Reset();
	Super::NativeDestruct();
}

URogueProgressionSubsystem* URogueUpgradeTreeWidgetBase::ResolveProgression()
{
	ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();
	URogueProgressionSubsystem* LocalProgression = LocalPlayer != nullptr ? LocalPlayer->GetSubsystem<URogueProgressionSubsystem>() : nullptr;
	if (Progression.Get() != LocalProgression)
	{
		if (Progression.IsValid()) Progression->OnProgressionChanged.RemoveDynamic(this, &URogueUpgradeTreeWidgetBase::HandleProgressionChanged);
		Progression = LocalProgression;
		if (LocalProgression != nullptr) LocalProgression->OnProgressionChanged.AddUniqueDynamic(this, &URogueUpgradeTreeWidgetBase::HandleProgressionChanged);
	}
	return LocalProgression;
}

namespace
{
	bool IsAttribute(const FRogueUpgradeTreeNode& Node)
	{
		return Node.Kind == ERogueMetaNodeKind::BaseStat || Node.Kind == ERogueMetaNodeKind::ArmorUnlock;
	}

	ERogueUpgradeType IconTypeFor(const FRogueUpgradeTreeNode& Node)
	{
		if (Node.Kind == ERogueMetaNodeKind::ArmorUnlock) return ERogueUpgradeType::ArmorCapacity;
		if (Node.Kind != ERogueMetaNodeKind::BaseStat) return Node.UpgradeType;
		switch (Node.Stat)
		{
		case ERogueMetaStat::AttackPower: return ERogueUpgradeType::AttackPower;
		case ERogueMetaStat::MaxHealth: return ERogueUpgradeType::MaxHealth;
		case ERogueMetaStat::ArmorCapacity: return ERogueUpgradeType::ArmorCapacity;
		case ERogueMetaStat::MoveSpeed: return ERogueUpgradeType::MoveSpeed;
		case ERogueMetaStat::PickupRadius: return ERogueUpgradeType::PickupRadius;
		case ERogueMetaStat::HealthRegen: return ERogueUpgradeType::Recovery;
		case ERogueMetaStat::AttackSpeed: return ERogueUpgradeType::AttackSpeed;
		case ERogueMetaStat::ExperienceGain: return ERogueUpgradeType::ExperienceGain;
		default: return Node.UpgradeType;
		}
	}

	FString StatTotal(const FRogueUpgradeTreeNode& Node, int32 Rank)
	{
		float Value = FMath::Max(0.f, Node.BonusPerRank) * Rank;
		FString Unit;
		switch (Node.Stat)
		{
		case ERogueMetaStat::ExperienceGain: Value *= 100.f; Unit = TEXT("%"); break;
		case ERogueMetaStat::MoveSpeed: Unit = TEXT(" 厘米/秒"); break;
		case ERogueMetaStat::PickupRadius: Unit = TEXT(" 厘米"); break;
		case ERogueMetaStat::AttackSpeed: Unit = TEXT(" 秒"); break;
		case ERogueMetaStat::HealthRegen: Unit = TEXT(" 点/秒"); break;
		default: break;
		}
		return TEXT("+") + FText::AsNumber(Value).ToString() + Unit;
	}

	FRogueUpgradeTreeNodeViewData DescribeNode(const FRogueUpgradeTreeNode& Node, const URogueUpgradeTreeDefinition& Definition,
		const FRogueProgressionSnapshot& Snapshot, int32 Balance, bool bWritable)
	{
		FRogueUpgradeTreeNodeViewData Data;
		Data.NodeId = Node.NodeId;
		Data.IconType = IconTypeFor(Node);
		Data.bWeaponIcon = Node.Kind == ERogueMetaNodeKind::Weapon;
		Data.Title = Node.Title;
		Data.Description = Node.Description;
		Data.CurrentRank = Definition.GetNodeRank(Snapshot, Node.NodeId);
		Data.MaximumRank = Definition.GetMaximumRank(Node);
		Data.Price = FMath::Max(1, Node.Cost);
		Data.bCanPurchase = bWritable && Definition.GetPurchaseFailure(Snapshot, Balance, Node.NodeId).IsEmpty();
		TArray<FString> Missing;
		for (const FName ParentId : Node.Prerequisites)
		{
			if (Definition.GetNodeRank(Snapshot, ParentId) > 0) continue;
			const FRogueUpgradeTreeNode* Parent = Definition.FindNode(ParentId);
			Missing.Add(Parent ? Parent->Title.ToString() : ParentId.ToString());
		}
		Data.Prerequisites = FText::FromString(FString::Join(Missing, TEXT("、")));
		if (Data.CurrentRank >= Data.MaximumRank)
		{
			Data.State = ERogueUpgradeTreeNodeState::Maxed;
			Data.StateLabel = FText::FromString(Data.MaximumRank > 1 ? TEXT("已满级") : TEXT("已解锁"));
			Data.Cost = FText::FromString(Node.bInitiallyUnlocked ? TEXT("初始") : TEXT("永久"));
		}
		else
		{
			Data.Cost = FText::FromString(FString::Printf(TEXT("%d 冰砖"), Data.Price));
			Data.State = !Missing.IsEmpty() ? ERogueUpgradeTreeNodeState::Locked
				: !Data.bCanPurchase ? ERogueUpgradeTreeNodeState::Unaffordable
				: Data.CurrentRank > 0 ? ERogueUpgradeTreeNodeState::Unlocked : ERogueUpgradeTreeNodeState::Available;
			Data.StateLabel = FText::FromString(!Missing.IsEmpty() ? TEXT("需前置")
				: !bWritable ? TEXT("只读") : !Data.bCanPurchase ? TEXT("冰砖不足")
				: Data.MaximumRank > 1 ? TEXT("可升级") : TEXT("可解锁"));
		}
		if (Node.Kind == ERogueMetaNodeKind::BaseStat)
		{
			Data.Rank = FText::FromString(FString::Printf(TEXT("%d / %d 级"), Data.CurrentRank, Data.MaximumRank));
			const FString Total = StatTotal(Node, Data.CurrentRank);
			Data.Bonus = FText::FromString(Data.CurrentRank >= Data.MaximumRank ? TEXT("累计  ") + Total
				: Total + TEXT("  →  ") + StatTotal(Node, Data.CurrentRank + 1));
		}
		else if (Node.Kind == ERogueMetaNodeKind::ArmorUnlock)
		{
			Data.Bonus = FText::FromString(TEXT("开启护甲与专属卡"));
		}
		return Data;
	}
}

void URogueUpgradeTreeWidgetBase::RefreshTree()
{
	URogueProgressionSubsystem* Local = ResolveProgression();
	const URogueUpgradeTreeDefinition* Definition = Local ? Local->GetDefinition() : nullptr;
	if (!Definition || !TreeCanvas || !NodeWidgetClass)
	{
		if (StatusText) StatusText->SetText(FText::FromString(TEXT("升级树暂不可用，请检查节点和升级树配置。")));
		if (ConfirmButton) ConfirmButton->SetIsEnabled(false);
		return;
	}

	TreeCanvas->ClearChildren();
	NodeWidgets.Reset();
	NodePrerequisites.Reset();
	TArray<FRogueUpgradeTreeNode> Nodes;
	TMap<FName, FVector2D> Sizes;
	const FVector2D FixedSize = NodeWidgetClass.GetDefaultObject()->LayoutSizeOverride;
	const bool bFixed = FixedSize.X > 0 && FixedSize.Y > 0;
	const FVector2D CardSize = bFixed && bAttributeTree ? FVector2D(390, 190) : FixedSize;
	// Custom WBP nodes without a fixed footprint can still be measured individually.
	TMap<FName, URogueUpgradeTreeNodeWidgetBase*> Measured;
	for (const FRogueUpgradeTreeNode& Node : Definition->GetNodes())
	{
		if (IsAttribute(Node) != bAttributeTree) continue;
		Nodes.Add(Node);
		if (bFixed) Sizes.Add(Node.NodeId, CardSize);
		else if (auto* Card = CreateWidget<URogueUpgradeTreeNodeWidgetBase>(GetOwningPlayer(), NodeWidgetClass))
		{
			TreeCanvas->AddChildToCanvas(Card);
			Card->SetViewData(DescribeNode(Node, *Definition, Local->GetSnapshot(), Local->GetIceBricks(), Local->IsSaveWritable()));
			Card->ForceLayoutPrepass();
			Sizes.Add(Node.NodeId, Card->GetPreferredLayoutSize(NodeSize));
			Measured.Add(Node.NodeId, Card);
		}
	}

	FVector2D Spacing = NodeSpacing;
	if (bFixed && bAttributeTree) Spacing.Y = 54;
	const FRogueUpgradeTreeLayout Full = RogueUpgradeTreeLayout::Build(Nodes, Sizes, NodeSize, Spacing, CanvasPadding);
	int32& Index = bAttributeTree ? AttributePageIndex : WeaponPageIndex;
	const FRogueUpgradeTreePage Page = bAttributeTree && bFixed
		? RogueUpgradeTreeLayout::ArrangeAttributes(Full, Index) : RogueUpgradeTreeLayout::Paginate(Full, Index);
	Index = Page.PageIndex;
	PageCount = Page.PageCount;
	bLayoutInvalid = !Page.Layout.InvalidPrerequisites.IsEmpty();
	NodePositions = Page.Layout.Positions;
	NodeSizes = Page.Layout.Sizes;
	for (const FRogueUpgradeTreeNode& Node : Nodes)
	{
		auto* Card = Measured.FindRef(Node.NodeId);
		if (!NodePositions.Contains(Node.NodeId))
		{
			if (Card) TreeCanvas->RemoveChild(Card);
			continue;
		}
		if (!Card)
		{
			Card = CreateWidget<URogueUpgradeTreeNodeWidgetBase>(GetOwningPlayer(), NodeWidgetClass);
			if (!Card) continue;
			TreeCanvas->AddChildToCanvas(Card);
		}
		NodeWidgets.Add(Card);
		NodePrerequisites.Add(Node.NodeId, Node.Prerequisites);
		Card->ViewData.NodeId = Node.NodeId;
		Card->OnNodePressed.AddUniqueDynamic(this, &URogueUpgradeTreeWidgetBase::SelectNode);
		if (UCanvasPanelSlot* NodeSlot = Cast<UCanvasPanelSlot>(Card->Slot))
		{
			NodeSlot->SetPosition(NodePositions.FindRef(Node.NodeId));
			NodeSlot->SetSize(NodeSizes.FindRef(Node.NodeId));
		}
	}
	if (TreeContentSize)
	{
		TreeContentSize->SetWidthOverride(FMath::Max(Page.Layout.ContentSize.X, 1.0));
		TreeContentSize->SetHeightOverride(FMath::Max(Page.Layout.ContentSize.Y, 1.0));
	}

	SelectedId = (bAttributeTree ? AttributeSelections : WeaponSelections).FindRef(Index);
	UpdatePageControls();
	RefreshCards();
}

void URogueUpgradeTreeWidgetBase::RefreshCards()
{
	URogueProgressionSubsystem* Local = Progression.Get();
	const URogueUpgradeTreeDefinition* Definition = Local ? Local->GetDefinition() : nullptr;
	if (!Definition) return;
	const FRogueProgressionSnapshot Snapshot = Local->GetSnapshot();
	const int32 Balance = Local->GetIceBricks();
	FText Status = Local->GetSaveError();
	if (Local->GetPendingBossRewardCount() > 0)
	{
		Status = FText::FromString(FString::Printf(TEXT("有 %d 个冰砖等待保存，系统会自动重试。%s"),
			Local->GetPendingBossRewardCount(), *Status.ToString()));
	}
	else if (bLayoutInvalid)
	{
		Status = FText::FromString(TEXT("部分前置关系无效，请检查升级树配置。"));
	}
	if (StatusText) StatusText->SetText(Status);
	if (IceBricksText) IceBricksText->SetText(FText::FromString(FString::Printf(TEXT("冰砖   %d"), Balance)));
	if (PageSubtitle)
	{
		const auto* Config = URogueGameBalanceAsset::GetDefaultGameBalance();
		PageSubtitle->SetText(FText::FromString(FString::Printf(TEXT("每击败一位首领获得 %d 冰砖   ·   进度自动保存在本机"),
			Config ? FMath::Max(Config->Rewards.BossIceBrickReward, 0) : 1)));
	}
	int32 Owned = 0, Total = 0;
	for (const auto& Node : Definition->GetNodes())
	{
		if (IsAttribute(Node) != bAttributeTree) continue;
		Owned += Definition->GetNodeRank(Snapshot, Node.NodeId);
		Total += Definition->GetMaximumRank(Node);
	}
	if (SectionText) SectionText->SetText(FText::FromString(FString::Printf(TEXT("%s    %d / %d"),
		bAttributeTree ? TEXT("强化进度") : TEXT("已解锁"), Owned, Total)));
	PurchasedNodes.Reset();
	FName Preferred;
	for (URogueUpgradeTreeNodeWidgetBase* Card : NodeWidgets)
	{
		const auto* Node = Definition->FindNode(Card->ViewData.NodeId);
		if (!Node) continue;
		Card->SetViewData(DescribeNode(*Node, *Definition, Snapshot, Balance, Local->IsSaveWritable()));
		if (Card->ViewData.CurrentRank > 0) PurchasedNodes.Add(Node->NodeId);
		if (Preferred.IsNone() && (Card->ViewData.bCanPurchase || Card->ViewData.State == ERogueUpgradeTreeNodeState::Unaffordable))
			Preferred = Node->NodeId;
	}
	if (!NodePositions.Contains(SelectedId))
		SelectedId = Preferred.IsNone() && !NodeWidgets.IsEmpty() ? NodeWidgets[0]->ViewData.NodeId : Preferred;
	UpdateSelection();
	OnTreeRefreshed(Balance, bAttributeTree);
}

void URogueUpgradeTreeWidgetBase::SelectNode(FName NodeId)
{
	if (!NodePositions.Contains(NodeId) || NodeId == SelectedId) return;
	SelectedId = NodeId;
	if (StatusText && Progression.IsValid() && Progression->GetSaveError().IsEmpty()
		&& !bLayoutInvalid && !Progression->GetPendingBossRewardCount()) StatusText->SetText(FText::GetEmpty());
	UpdateSelection();
}

void URogueUpgradeTreeWidgetBase::UpdateSelection()
{
	MissingParentId = NAME_None;
	URogueUpgradeTreeNodeWidgetBase* Selected = nullptr;
	for (URogueUpgradeTreeNodeWidgetBase* Card : NodeWidgets)
	{
		const bool bSelected = Card->ViewData.NodeId == SelectedId;
		Card->SetSelected(bSelected);
		if (bSelected) Selected = Card;
	}
	const auto* Definition = Progression.IsValid() ? Progression->GetDefinition() : nullptr;
	const auto* Node = Definition ? Definition->FindNode(SelectedId) : nullptr;
	if (JumpButton) JumpButton->SetVisibility(ESlateVisibility::Collapsed);
	if (!Selected || !Node)
	{
		if (ConfirmButton) ConfirmButton->SetIsEnabled(false);
		if (DetailTitle) DetailTitle->SetText(FText::FromString(TEXT("暂无节点")));
		for (FName Name : {FName(TEXT("DetailDisc")), FName(TEXT("ActionNotice"))})
			if (auto* Decoration = GetWidgetFromName(Name)) Decoration->SetVisibility(ESlateVisibility::Hidden);
		if (DetailIcon) DetailIcon->SetVisibility(ESlateVisibility::Hidden);
		for (UTextBlock* Label : {DetailKind.Get(), DetailDescription.Get(), DetailRank.Get(), DetailCost.Get(), DetailHint.Get(), ConfirmLabel.Get()})
			if (Label) Label->SetText(FText::GetEmpty());
		return;
	}

	(bAttributeTree ? AttributeSelections : WeaponSelections).Add(GetCurrentPageNumber() - 1, SelectedId);
	const auto& Data = Selected->ViewData;
	Selected->ApplyIcon(DetailIcon, Cast<UBorder>(GetWidgetFromName(TEXT("DetailDisc"))));
	if (DetailTitle) DetailTitle->SetText(Data.Title);
	if (DetailDescription) DetailDescription->SetText(Data.Description);
	if (DetailKind) DetailKind->SetText(FText::FromString(Data.bWeaponIcon ? TEXT("武器")
		: Node->Kind == ERogueMetaNodeKind::UpgradeCard ? TEXT("专属卡")
		: Node->Kind == ERogueMetaNodeKind::ArmorUnlock ? TEXT("护甲") : TEXT("基础属性")));
	const bool bComplete = Data.State == ERogueUpgradeTreeNodeState::Maxed;
	const int32 Balance = Progression->GetIceBricks();
	const bool bLevel = Data.MaximumRank > 1;
	FString Rank = bLevel ? TEXT("等级   ") + Data.Rank.ToString() : Node->bInitiallyUnlocked ? TEXT("初始开放")
		: bComplete ? TEXT("永久解锁") : TEXT("未解锁");
	if (DetailRank) DetailRank->SetText(FText::FromString(Rank));
	if (DetailCost) DetailCost->SetText(bComplete ? Data.StateLabel : Data.Cost);
	FString Action, Hint;
	if (bComplete)
	{
		Action = Data.StateLabel.ToString();
		if (bLevel) Hint = Data.Bonus.ToString();
	}
	else if (!Data.Prerequisites.IsEmpty())
	{
		Action = TEXT("前置未解锁");
		Hint = TEXT("需要  ") + Data.Prerequisites.ToString();
		for (FName Id : Node->Prerequisites)
		{
			const auto* Parent = Definition->FindNode(Id);
			if (!Parent || !NodePositions.Contains(Id) || PurchasedNodes.Contains(Id)) continue;
			MissingParentId = Id;
			Action = TEXT("需先解锁「") + Data.Prerequisites.ToString() + TEXT("」");
			Hint.Reset();
			if (JumpLabel) JumpLabel->SetText(FText::FromString(TEXT("查看前置  →")));
			if (JumpButton) JumpButton->SetVisibility(ESlateVisibility::Visible);
			break;
		}
	}
	else if (!Progression->IsSaveWritable())
	{
		Action = TEXT("存档不可写");
	}
	else if (!Data.bCanPurchase)
	{
		Action = FString::Printf(TEXT("还差 %d 冰砖"), FMath::Max(0, Data.Price - Balance));
	}
	else
	{
		Action = FString::Printf(TEXT("%s    ·    %d 冰砖"), bLevel ? TEXT("升级") : TEXT("解锁"), Data.Price);
		Hint = FString::Printf(TEXT("购买后剩余 %d 冰砖"), Balance - Data.Price);
	}
	if (DetailHint) DetailHint->SetText(FText::FromString(Hint));
	if (ConfirmButton)
	{
		ConfirmButton->SetIsEnabled(Data.bCanPurchase);
		ConfirmButton->SetVisibility(Data.bCanPurchase ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (auto* Notice = Cast<UTextBlock>(GetWidgetFromName(TEXT("ActionNotice"))))
	{
		Notice->SetText(FText::FromString(Action));
		Notice->SetColorAndOpacity(FLinearColor(FColor::FromHex(bComplete ? TEXT("206767") : TEXT("942E42"))));
		Notice->SetVisibility(!Data.bCanPurchase ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (ConfirmLabel) ConfirmLabel->SetText(FText::FromString(Action));
}

void URogueUpgradeTreeWidgetBase::BeginConfirmation()
{
	PressedNodeId = SelectedId;
	const auto* Definition = Progression.IsValid() ? Progression->GetDefinition() : nullptr;
	PressedRank = Definition ? Definition->GetNodeRank(Progression->GetSnapshot(), PressedNodeId) : INDEX_NONE;
}

void URogueUpgradeTreeWidgetBase::FinishConfirmation()
{
	// Never apply a release to a different selection or a rank changed while holding the mouse.
	const auto* Definition = Progression.IsValid() ? Progression->GetDefinition() : nullptr;
	const bool bSamePurchase = PressedNodeId == SelectedId && Definition
		&& PressedRank == Definition->GetNodeRank(Progression->GetSnapshot(), SelectedId);
	PressedNodeId = NAME_None;
	if (bSamePurchase) ConfirmSelection();
}

void URogueUpgradeTreeWidgetBase::ConfirmSelection()
{
	if (ConfirmButton && ConfirmButton->GetIsEnabled() && !SelectedId.IsNone()) PurchaseNode(SelectedId);
}

void URogueUpgradeTreeWidgetBase::JumpToPrerequisite()
{
	if (!MissingParentId.IsNone()) SelectNode(MissingParentId);
}

void URogueUpgradeTreeWidgetBase::UpdatePageControls()
{
	const int32 Index = GetCurrentPageNumber() - 1;
	if (PreviousPageButton) PreviousPageButton->SetIsEnabled(Index > 0);
	if (NextPageButton) NextPageButton->SetIsEnabled(Index + 1 < PageCount);
	if (PageNumberText) PageNumberText->SetText(FText::FromString(FString::Printf(TEXT("%d  /  %d"), Index + 1, PageCount)));
	if (auto* Shore = GetWidgetFromName(TEXT("ToriiShore")))
		Shore->SetVisibility(bAttributeTree ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
	if (auto* Footer = Cast<UTextBlock>(GetWidgetFromName(TEXT("FooterText"))))
		Footer->SetText(FText::FromString(PageCount > 1 ? TEXT("方向键  选择      Tab  切换分类      Enter  确认      滚轮  翻页")
			: TEXT("方向键  选择      Tab  切换分类      Enter  确认")));
	if (auto* Pager = GetWidgetFromName(TEXT("PaginationCanvas")))
		Pager->SetVisibility(PageCount > 1 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	for (UButton* Tab : {WeaponsTabButton.Get(), AttributesTabButton.Get()})
	{
		if (!Tab) continue;
		const bool bActive = (Tab == AttributesTabButton) == bAttributeTree;
		Tab->SetBackgroundColor(bActive ? FColor::FromHex(TEXT("AA3544")) : FColor::FromHex(TEXT("293049")));
		if (auto* Label = Cast<UTextBlock>(Tab->GetChildAt(0)))
			Label->SetColorAndOpacity(FLinearColor(FColor::FromHex(bActive ? TEXT("FFF4D9") : TEXT("D3D6E7"))));
	}
}

void URogueUpgradeTreeWidgetBase::PreviousPage() { ChangePage(-1); }
void URogueUpgradeTreeWidgetBase::NextPage() { ChangePage(1); }

void URogueUpgradeTreeWidgetBase::ChangePage(int32 Delta)
{
	int32& CurrentPage = bAttributeTree ? AttributePageIndex : WeaponPageIndex;
	const int32 NewPage = FMath::Clamp(CurrentPage + Delta, 0, FMath::Max(0, PageCount - 1));
	if (NewPage == CurrentPage) return;
	CurrentPage = NewPage;
	RefreshTree();
	if (TreeScrollBox) TreeScrollBox->ScrollToStart();
}

void URogueUpgradeTreeWidgetBase::ShowWeaponTree() { SetCategory(false); }
void URogueUpgradeTreeWidgetBase::ShowAttributeTree() { SetCategory(true); }

void URogueUpgradeTreeWidgetBase::SetCategory(bool bShowAttributes)
{
	if (bAttributeTree == bShowAttributes) return;
	bAttributeTree = bShowAttributes;
	RefreshTree();
	if (TreeScrollBox) TreeScrollBox->ScrollToStart();
}

void URogueUpgradeTreeWidgetBase::HandleProgressionChanged()
{
	// CommitCandidate broadcasts synchronously. Keep the existing cards, focus and scroll position.
	if (IsVisible()) RefreshCards();
}

void URogueUpgradeTreeWidgetBase::PurchaseNode(FName NodeId)
{
	FText Message;
	URogueProgressionSubsystem* Local = ResolveProgression();
	const bool bSucceeded = Local && Local->TryPurchaseNode(NodeId, Message);
	if (!Local) Message = FText::FromString(TEXT("本地玩家存档尚未就绪。"));
	else if (bSucceeded)
	{
		const auto* Definition = Local->GetDefinition();
		const auto* Node = Definition ? Definition->FindNode(NodeId) : nullptr;
		if (Node)
		{
			const int32 Level = Definition->GetNodeRank(Local->GetSnapshot(), NodeId);
			Message = FText::FromString(Node->Kind == ERogueMetaNodeKind::BaseStat
				? FString::Printf(TEXT("%s已升至 %d 级，已保存"), *Node->Title.ToString(), Level)
				: FString::Printf(TEXT("已解锁「%s」，已保存"), *Node->Title.ToString()));
		}
	}
	else RefreshCards();
	if (StatusText) StatusText->SetText(Message);
	OnPurchaseResult(NodeId, bSucceeded, Message);
}

void URogueUpgradeTreeWidgetBase::CloseTree()
{
	if (ARogueHUD* HUD = OwningRogueHUD.Get()) HUD->CloseUpgradeTree();
}

void URogueUpgradeTreeWidgetBase::MoveSelection(FVector2D Direction)
{
	if (!NodePositions.Contains(SelectedId)) return;
	const FVector2D Origin = NodePositions.FindRef(SelectedId) + NodeSizes.FindRef(SelectedId) * .5;
	double Best = TNumericLimits<double>::Max();
	URogueUpgradeTreeNodeWidgetBase* Target = nullptr;
	for (URogueUpgradeTreeNodeWidgetBase* Card : NodeWidgets)
	{
		const FName Id = Card->ViewData.NodeId;
		const FVector2D Offset = NodePositions.FindRef(Id) + NodeSizes.FindRef(Id) * .5 - Origin;
		const double Along = Offset | Direction;
		if (Along <= 1.) continue;
		const double Score = Along + FMath::Abs(Offset ^ Direction) * 3.;
		if (Score < Best) { Best = Score; Target = Card; }
	}
	if (!Target) return;
	SelectNode(Target->ViewData.NodeId);
	if (TreeScrollBox && TreeScrollBox->GetScrollOffsetOfEnd() > 1.f)
		TreeScrollBox->ScrollWidgetIntoView(Target, true);
}

FReply URogueUpgradeTreeWidgetBase::NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (PageCount <= 1 || (TreeScrollBox && TreeScrollBox->GetScrollOffsetOfEnd() > 1.f))
		return Super::NativeOnMouseWheel(Geometry, Event);
	ChangePage(Event.GetWheelDelta() < 0.f ? 1 : -1);
	return FReply::Handled();
}

FReply URogueUpgradeTreeWidgetBase::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right) CloseTree();
	else if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left) MoveSelection({-1, 0});
	else if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right) MoveSelection({1, 0});
	else if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up) MoveSelection({0, -1});
	else if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down) MoveSelection({0, 1});
	else if (Key == EKeys::Q || Key == EKeys::PageUp || Key == EKeys::Gamepad_LeftShoulder) PreviousPage();
	else if (Key == EKeys::E || Key == EKeys::PageDown || Key == EKeys::Gamepad_RightShoulder) NextPage();
	else if (Key == EKeys::Tab || Key == EKeys::Gamepad_FaceButton_Top)
	{
		if (!Event.IsRepeat()) SetCategory(!bAttributeTree);
	}
	else if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		if (!Event.IsRepeat() && !(ConfirmButton && ConfirmButton->IsPressed()))
		{
			if (!MissingParentId.IsNone()) JumpToPrerequisite();
			else ConfirmSelection();
		}
	}
	else return Super::NativeOnPreviewKeyDown(Geometry, Event);
	return FReply::Handled();
}

int32 URogueUpgradeTreeWidgetBase::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 BaseLayer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	if (TreeCanvas == nullptr || !TreeCanvas->IsVisible()) return BaseLayer;
	// Paint geometries use window coordinates. Cached/tick geometries include the
	// desktop window offset, which must never be mixed into NativePaint coordinates.
	const FRogueUpgradeTreePaintSpace PaintSpace = RogueUpgradeTreePaintSpace::Resolve(*TreeCanvas, TreeScrollBox, MyCullingRect);
	const FGeometry& CanvasGeometry = PaintSpace.CanvasGeometry;
	if (CanvasGeometry.GetLocalSize().IsNearlyZero()) return BaseLayer;
	OutDrawElements.PushClip(FSlateClippingZone(PaintSpace.Clip));
	const FPaintGeometry ConnectionGeometry = CanvasGeometry.ToPaintGeometry();
	for (const TPair<FName, TArray<FName>>& Entry : NodePrerequisites)
	{
		const FVector2D* Child = NodePositions.Find(Entry.Key);
		if (Child == nullptr) continue;
		for (const FName ParentId : Entry.Value)
		{
			const FVector2D* Parent = NodePositions.Find(ParentId);
			if (Parent == nullptr) continue;
			const bool bUpward = Child->Y <= Parent->Y;
			const FVector2D ParentSize = NodeSizes.FindRef(ParentId);
			const FVector2D ChildSize = NodeSizes.FindRef(Entry.Key);
			const FVector2D Start = *Parent + FVector2D(ParentSize.X * 0.5f, bUpward ? -6.0f : ParentSize.Y + 6.0f);
			const FVector2D End = *Child + FVector2D(ChildSize.X * 0.5f, bUpward ? ChildSize.Y + 8.0f : -8.0f);
			const float MiddleY = (Start.Y + End.Y) * 0.5f;
			const FLinearColor Color = (PurchasedNodes.Contains(ParentId) ? UnlockedConnectionColor : LockedConnectionColor)
				* InWidgetStyle.GetColorAndOpacityTint();
			TArray<FVector2D> Line;
			Line = { Start, FVector2D(Start.X, MiddleY), FVector2D(End.X, MiddleY), End };
			FSlateDrawElement::MakeLines(OutDrawElements, BaseLayer + 1, ConnectionGeometry, Line,
				ESlateDrawEffect::None, Color, true, ConnectionThickness);
			const float ArrowDirection = bUpward ? 1.0f : -1.0f;
			TArray<FVector2D> Arrow = { End + FVector2D(-6.0f, ArrowDirection * 8.0f), End,
				End + FVector2D(6.0f, ArrowDirection * 8.0f) };
			FSlateDrawElement::MakeLines(OutDrawElements, BaseLayer + 1, ConnectionGeometry, Arrow,
				ESlateDrawEffect::None, Color, true, ConnectionThickness);
		}
	}
	OutDrawElements.PopClip();
	return BaseLayer + 1;
}


bool URogueUpgradeTreeWidgetBase::GetNodeLayoutBounds(FName NodeId, FVector2D& Position, FVector2D& Size) const
{
	const FVector2D* FoundPosition = NodePositions.Find(NodeId);
	const FVector2D* FoundSize = NodeSizes.Find(NodeId);
	Position = FoundPosition != nullptr ? *FoundPosition : FVector2D::ZeroVector;
	Size = FoundSize != nullptr ? *FoundSize : FVector2D::ZeroVector;
	return FoundPosition != nullptr && FoundSize != nullptr;
}
