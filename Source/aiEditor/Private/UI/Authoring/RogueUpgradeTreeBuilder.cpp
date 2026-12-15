#include "RogueUpgradeTreeBuilder.h"
#include "RogueMenuPageDesign.h"
#include "UI/RoguePresentationTheme.h"
#include "UI/Widgets/RogueUpgradeTreeWidgetBase.h"
#include "Components/ScrollBox.h"

namespace RogueMenuPageDesign
{
	static void Pager(FDesigner& D, UCanvasPanel* Canvas)
	{
		auto* Panel = D.Widget<UCanvasPanel>(TEXT("PaginationCanvas"));
		Place(Canvas, Panel, 867, 975, 434, 54);
		Place(Panel, D.Button(TEXT("PreviousPageButton"), TEXT("PreviousPageLabel"), TEXT("Q   上一页"), 17), 0, 0, 154, 54);
		Place(Panel, D.Text(TEXT("PageNumberText"), TEXT("1  /  2"), 19, Gold, ETextJustify::Center), 158, 9, 118, 38);
		Place(Panel, D.Button(TEXT("NextPageButton"), TEXT("NextPageLabel"), TEXT("下一页   E"), 17), 280, 0, 154, 54);
	}
}

bool URogueUpgradeTreeBuilder::BuildUpgradeTree(UWidgetBlueprint* Blueprint)
{
	using namespace RogueMenuPageDesign;
	if (!Blueprint || !Blueprint->WidgetTree || !Blueprint->ParentClass->IsChildOf(URogueUpgradeTreeWidgetBase::StaticClass())) return false;
	FDesigner D(Blueprint);
	auto* Page = MoonlitPage(D);
	if (!Page) return false;
	Place(Page, D.Text(TEXT("PageTitle"), TEXT("永久升级树"), 35, Cream, ETextJustify::Left, true), 157, 33, 290, 74);
	Place(Page, D.Text(TEXT("PageSubtitle"), TEXT(""), 16, Faded), 460, 56, 905, 44);
	Place(Page, D.Text(TEXT("IceBricksText"), TEXT("冰砖   0"), 25, Color(TEXT("B9EEFF")), ETextJustify::Right), 1300, 45, 296, 60);
	Place(Page, D.Button(TEXT("CloseButton"), TEXT("CloseLabel"), TEXT("返回主菜单   Esc"), 17), 1640, 41, 214, 58);
	Place(Page, D.Box(TEXT("HeaderLine"), Color(TEXT("EEC8956C"))), 68, 120, 1784, 1);
	Place(Page, D.Button(TEXT("WeaponsTabButton"), TEXT("WeaponsTabLabel"), TEXT("武器与专属卡"), 20, Red), 73, 156, 258, 60);
	Place(Page, D.Button(TEXT("AttributesTabButton"), TEXT("AttributesTabLabel"), TEXT("基础属性"), 20), 349, 156, 217, 60);
	Place(Page, D.Text(TEXT("SectionText"), TEXT(""), 18, Gold, ETextJustify::Right), 805, 168, 490, 42);

	auto* Scroll = D.Widget<UScrollBox>(TEXT("TreeScrollBox"));
	Scroll->SetVisibility(ESlateVisibility::Visible);
	Scroll->SetConsumeMouseWheel(EConsumeMouseWheel::WhenScrollingPossible);
	Scroll->SetAllowOverscroll(false);
	Place(Page, Scroll, 63, 232, 1244, 716);
	auto* GridScale = D.Widget<UScaleBox>(TEXT("TreeScaleBox"));
	GridScale->SetStretch(EStretch::ScaleToFitX);
	GridScale->SetStretchDirection(EStretchDirection::DownOnly);
	Scroll->AddChild(GridScale);
	auto* GridSize = D.Widget<USizeBox>(TEXT("TreeContentSize"));
	GridSize->SetWidthOverride(1244);
	GridSize->SetHeightOverride(710);
	GridScale->AddChild(GridSize);
	GridSize->AddChild(D.Widget<UCanvasPanel>(TEXT("TreeCanvas")));
	Pager(D, Page);
	Place(Page, D.Text(TEXT("FooterText"), TEXT("方向键  选择      Tab  切换分类      Enter  确认      滚轮  翻页"), 16, Faded), 74, 985, 780, 42);

	auto* Panel = D.Widget<UCanvasPanel>(TEXT("DetailCanvas"));
	Place(Page, Panel, 1340, 143, 526, 819);
	Fill(Panel, D.Art(TEXT("DetailPaper"), TEXT("touhou_panel_paper"), 1.f, .16f));
	Place(Panel, D.Text(TEXT("DetailKind"), TEXT("专属卡"), 18, Red, ETextJustify::Center), 80, 49, 366, 38);
	Place(Panel, D.Art(TEXT("DetailHalo"), TEXT("touhou_spell_seal_v2"), .13f), 161, 88, 204, 204);
	Place(Panel, D.Box(TEXT("DetailDisc"), Indigo), 175, 102, 176, 176);
	Place(Panel, D.Art(TEXT("DetailIcon")), 181, 108, 164, 164);
	Place(Panel, D.Text(TEXT("DetailTitle"), TEXT(""), 32, Ink, ETextJustify::Center, true), 45, 294, 436, 61);
	Place(Panel, D.Box(TEXT("UpperRule"), Color(TEXT("B48461A0"))), 57, 366, 412, 1);
	auto* Description = D.Text(TEXT("DetailDescription"), TEXT(""), 18, Ink);
	Description->SetAutoWrapText(true);
	Description->SetWrapTextAt(408.f);
	Description->SetLineHeightPercentage(1.16f);
	Place(Panel, Description, 60, 389, 410, 185);
	Place(Panel, D.Box(TEXT("LowerRule"), Color(TEXT("B48461A0"))), 57, 583, 412, 1);
	Place(Panel, D.Text(TEXT("DetailRank"), TEXT(""), 18, Ink), 60, 602, 217, 42);
	Place(Panel, D.Text(TEXT("DetailCost"), TEXT(""), 18, Red, ETextJustify::Right), 276, 602, 190, 42);
	Place(Panel, D.Text(TEXT("DetailHint"), TEXT(""), 16, Red, ETextJustify::Center), 44, 652, 438, 40);
	Place(Panel, D.Text(TEXT("ActionNotice"), TEXT(""), 22, Red, ETextJustify::Center), 59, 707, 408, 57);
	Place(Panel, D.Button(TEXT("ConfirmButton"), TEXT("ConfirmLabel"), TEXT("解锁"), 21, Red), 59, 699, 408, 68);
	Place(Panel, D.Button(TEXT("JumpButton"), TEXT("JumpLabel"), TEXT("前往"), 18), 59, 642, 408, 52);
	Place(Page, D.Text(TEXT("StatusText"), TEXT(""), 17, Gold, ETextJustify::Center), 1320, 983, 560, 72);
	CastChecked<UTextBlock>(Blueprint->WidgetTree->FindWidget(TEXT("StatusText")))->SetAutoWrapText(true);
	if (!D.Finish()) return false;
	auto* Defaults = CastChecked<URogueUpgradeTreeWidgetBase>(Blueprint->GeneratedClass->GetDefaultObject());
	Defaults->Modify();
	Defaults->NodeSpacing = FVector2D(24,35);
	Defaults->CanvasPadding = FVector2D(10,10);
	Defaults->NodeSize = FVector2D(288,110);
	Defaults->LockedConnectionColor = Color(TEXT("AFB6D2"));
	Defaults->UnlockedConnectionColor = Gold;
	Defaults->ConnectionThickness = 2.5f;
	return true;
}

bool URogueUpgradeTreeBuilder::BuildUpgradeTreeNode(UWidgetBlueprint* Blueprint)
{
	using namespace RogueMenuPageDesign;
	if (!Blueprint || !Blueprint->WidgetTree || !Blueprint->ParentClass->IsChildOf(URogueUpgradeTreeNodeWidgetBase::StaticClass())) return false;
	FDesigner D(Blueprint);
	auto* Root = D.Root();
	Fill(Root, D.Box(TEXT("StateBorder"), Indigo, 9.f, Color(TEXT("F1DBBE66")), 1.f));
	auto* Frame = D.Box(TEXT("SelectionFrame"), FLinearColor::White);
	Frame->SetBrush(FSlateRoundedBoxBrush(FLinearColor::Transparent, 11.f, Color(TEXT("FFCA7F")), 3.f));
	Fill(Root, Frame, FMargin(-4));
	Place(Root, D.Box(TEXT("StateMark"), Gold, 2.f), 0, 21, 5, 68);
	Place(Root, D.Box(TEXT("IconDisc"), Color(TEXT("F1E5D7")), 38.f, Color(TEXT("F6C794")), 1.f), 18, 20, 70, 70);
	Place(Root, D.Art(TEXT("ArtIcon")), 22, 24, 62, 62);
	Place(Root, D.Text(TEXT("TitleText"), TEXT("冰符 · 寒弹"), 19, Cream), 103, 17, 177, 39);
	Place(Root, D.Text(TEXT("StateText"), TEXT("可解锁"), 14, Gold), 104, 62, 89, 34);
	Place(Root, D.Text(TEXT("CostText"), TEXT("5 冰砖"), 14, Gold, ETextJustify::Right), 194, 62, 76, 34);
	Place(Root, D.Text(TEXT("RankText"), TEXT(""), 17, Gold, ETextJustify::Right), 280, 20, 91, 40);
	for (int32 Index = 0; Index < 5; ++Index)
	{
		auto* Pip = D.Box(*FString::Printf(TEXT("RankPip%d"), Index), Gold, 2.f);
		Place(Root, Pip, 288 + Index * 17, 70, 13, 8);
	}
	Place(Root, D.Text(TEXT("BonusText"), TEXT(""), 18, Cream), 29, 122, 347, 49);
	Fill(Root, D.Button(TEXT("PurchaseButton"), nullptr, nullptr, 0, FLinearColor::White));
	if (!D.Finish()) return false;
	auto* Defaults = CastChecked<URogueUpgradeTreeNodeWidgetBase>(Blueprint->GeneratedClass->GetDefaultObject());
	Defaults->Modify();
	Defaults->DesignSizeMode = EDesignPreviewSizeMode::Custom;
	Defaults->DesignTimeSize = FVector2D(288,110);
	Defaults->LayoutSizeOverride = Defaults->DesignTimeSize;
	Defaults->CaptureDesignerSize();
	Defaults->LockedColor = Color(TEXT("20253BF5"));
	Defaults->UnaffordableColor = Color(TEXT("383B58"));
	Defaults->AvailableColor = Color(TEXT("533446"));
	Defaults->UnlockedColor = Color(TEXT("533446"));
	Defaults->CompletedColor = Color(TEXT("1C4651"));
	Defaults->bBlueprintHandlesStateStyle = false;
	if (!Defaults->PresentationTheme)
		Defaults->PresentationTheme = LoadObject<URoguePresentationTheme>(nullptr, TEXT("/Game/GameAssets/ArtDirection/Completion/DA_ArtPresentation.DA_ArtPresentation"));
	return Defaults->PresentationTheme != nullptr;
}

bool URogueUpgradeTreeBuilder::AddPaginationControls(UWidgetBlueprint* Blueprint)
{
	using namespace RogueMenuPageDesign;
	if (!Blueprint || !Blueprint->WidgetTree) return false;
	if (Blueprint->WidgetTree->FindWidget(TEXT("PaginationCanvas"))) return true;
	auto* Page = Cast<UCanvasPanel>(Blueprint->WidgetTree->FindWidget(TEXT("PageCanvas")));
	if (!Page) return false;
	FDesigner D(Blueprint);
	Pager(D, Page);
	return D.Finish();
}

bool URogueUpgradeTreeBuilder::UpdateMainMenuEntry(UWidgetBlueprint* Blueprint)
{
	if (!Blueprint || !Blueprint->WidgetTree) return false;
	auto* Entry = Blueprint->WidgetTree->FindWidget(TEXT("SkillTreeButton"));
	if (!Entry) return false;
	UTextBlock* Label = nullptr;
	UWidgetTree::ForWidgetAndChildren(Entry, [&Label](UWidget* Child)
	{
		if (!Label) Label = Cast<UTextBlock>(Child);
	});
	if (!Label) return false;
	Blueprint->Modify();
	Label->Modify();
	Label->SetText(FText::FromString(TEXT("升级树")));
	return RogueWidgetAuthoring::Finish(Blueprint);
}
