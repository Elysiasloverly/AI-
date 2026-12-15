#include "RogueWidgetBuilder.h"
#include "RogueMenuPageDesign.h"
#include "Materials/MaterialInterface.h"
#include "UI/Widgets/RogueTutorialWidgetBase.h"
#include "Blueprint/WidgetTree.h"
#include "WidgetBlueprint.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Engine/Font.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace RogueGuideBuilder
{
const FLinearColor Ink(.065f,.085f,.12f,1), Muted(.23f,.28f,.33f,1), Paper(.94f,.92f,.86f,1), Red(.46f,.10f,.18f,1), Blue(.08f,.27f,.34f,1);
template<class T> T* Make(UWidgetBlueprint* BP,FName Name) { return BP->WidgetTree->ConstructWidget<T>(T::StaticClass(),Name); }
UCanvasPanel* Reset(UWidgetBlueprint* BP)
{
    BP->Modify(); BP->WidgetTree->Modify();
    auto* Root=Make<UCanvasPanel>(BP,TEXT("GuideRoot")); BP->WidgetTree->RootWidget=Root; return Root;
}
void Stretch(UCanvasPanel* Root,UWidget* W,FMargin Margin=FMargin(0))
{
    auto* Slot=Root->AddChildToCanvas(W); Slot->SetAnchors(FAnchors(0,0,1,1)); Slot->SetOffsets(Margin);
}
UTextBlock* Text(UWidgetBlueprint* BP,FName Name,const FString& Value,int32 Font=22,FLinearColor Color=Ink)
{
    auto* W=Make<UTextBlock>(BP,Name);W->SetText(FText::FromString(Value));
    W->SetFont(FSlateFontInfo(URogueWidgetBuilder::GetOrCreateProjectFont(),Font));W->SetColorAndOpacity(Color);
    W->SetAutoWrapText(true); W->SetLineHeightPercentage(1.35f); W->SetVisibility(ESlateVisibility::HitTestInvisible);return W;
}
UBorder* Frame(UWidgetBlueprint* BP,FName Name,FLinearColor Color,FMargin Padding=FMargin(24))
{
    auto* W=Make<UBorder>(BP,Name); W->SetBrush(FSlateRoundedBoxBrush(Color,10.f)); W->SetPadding(Padding);return W;
}
void Add(UVerticalBox* Box,UWidget* W,FMargin Margin=FMargin(0,0,0,12),bool Fill=false)
{
    auto* Slot=Box->AddChildToVerticalBox(W);Slot->SetPadding(Margin); if(Fill)Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
}
UButton* Button(UWidgetBlueprint* BP,FName Name,const FString& Label)
{
    auto* W=Make<UButton>(BP,Name);FButtonStyle S;
    S.Normal=FSlateRoundedBoxBrush(FLinearColor(.84f,.87f,.85f,1),8.f);
    S.Hovered=FSlateRoundedBoxBrush(FLinearColor(.69f,.82f,.85f,1),8.f);
    S.Pressed=FSlateRoundedBoxBrush(FLinearColor(.59f,.72f,.76f,1),8.f);
    S.Disabled=FSlateRoundedBoxBrush(FLinearColor(.78f,.65f,.62f,1),8.f);
    W->SetStyle(S);
    auto* T=Text(BP,FName(*(Name.ToString()+TEXT("Label"))),Label,22);T->SetJustification(ETextJustify::Center);W->AddChild(T);
    Cast<UButtonSlot>(T->Slot)->SetPadding(FMargin(20,13));return W;
}
void Finish(UWidgetBlueprint* BP)
{
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);FKismetEditorUtilities::CompileBlueprint(BP);BP->MarkPackageDirty();
}
}

bool URogueWidgetBuilder::BuildVictoryScreen(UWidgetBlueprint* BP)
{
    using namespace RogueGuideBuilder;
    if(!BP||!BP->WidgetTree)return false;
    auto* Root=Reset(BP);Stretch(Root,Frame(BP,TEXT("Backdrop"),FLinearColor(.025f,.04f,.075f,1.f)));
    auto* Panel=Frame(BP,TEXT("VictoryPanel"),Paper,FMargin(58,42));
    auto* Slot=Root->AddChildToCanvas(Panel);Slot->SetAnchors(FAnchors(.5f,.5f));Slot->SetAlignment(FVector2D(.5f,.5f));Slot->SetSize(FVector2D(980,720));
    auto* Box=Make<UVerticalBox>(BP,TEXT("VictoryContent"));Panel->SetContent(Box);
    Add(Box,Text(BP,TEXT("SealText"),TEXT("百波终章  /  SPELL CLEAR"),20,Red),FMargin(0,0,0,18));
    Add(Box,Text(BP,TEXT("TitleText"),TEXT("异变解决"),52,Red),FMargin(0,0,0,12));
    Add(Box,Text(BP,TEXT("SummaryText"),TEXT("抵达第 100 波，神社的长夜终于迎来曙光。"),24),FMargin(0,0,0,36));
    auto* Stats=Make<UHorizontalBox>(BP,TEXT("ResultStats"));Add(Box,Stats,FMargin(0,0,0,32));
    const TCHAR* Names[]={TEXT("Wave"),TEXT("Time"),TEXT("Kills")};const TCHAR* Labels[]={TEXT("抵达波次"),TEXT("战斗用时"),TEXT("全队击败")};
    for(int32 I=0;I<3;++I)
    {
        const FString Name=Names[I];auto* Card=Frame(BP,FName(*(Name+TEXT("Card"))),FLinearColor(.85f,.88f,.85f,1));
        auto* C=Make<UVerticalBox>(BP,FName(*(Name+TEXT("Content"))));Card->SetContent(C);
        Add(C,Text(BP,FName(*(Name+TEXT("Label"))),Labels[I],20,Muted));
        Add(C,Text(BP,FName(*(Name+TEXT("Text"))),I==0?TEXT("100"):TEXT("—"),34,Blue),FMargin(0));
        auto* CS=Stats->AddChildToHorizontalBox(Card);CS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));CS->SetPadding(FMargin(0,0,I<2?16:0,0));
    }
    Add(Box,Text(BP,TEXT("SaveHintText"),TEXT("已保存的冰砖与永久解锁进度会保留。"),20,Muted),FMargin(0,0,0,24));
    Add(Box,Button(BP,TEXT("MainMenuButton"),TEXT("返回主菜单")),FMargin(0));
    Finish(BP);return true;
}

namespace RogueTutorialDesign
{
	using namespace RogueMenuPageDesign;
	const FLinearColor Rule = Color(TEXT("AF805E80"));
	const FLinearColor Teal = Color(TEXT("22606C"));

	UTextBlock* Paragraph(FDesigner& D, UCanvasPanel* Page, const FString& Name, const FString& Body,
		int32 X, int32 Y, int32 W, int32 H, int32 FontSize = 18)
	{
		auto* Label = D.Text(*Name, *Body, FontSize, Ink);
		Label->SetFont(FSlateFontInfo(D.Body, FontSize, TEXT("Regular")));
		Label->SetAutoWrapText(true);
		Label->SetWrapTextAt(W);
		Label->SetLineHeightPercentage(1.20f);
		Place(Page, Label, X, Y, W, H);
		return Label;
	}

	// Keep the same text and icon names used by the enemy and spell editors.
	bool Entry(FDesigner& D, UCanvasPanel* Page, const FJsonObject& Card, const FString& Prefix, int32 Index, bool bIntro)
	{
		const int32 X = bIntro ? 560 : (Index % 2) * 687 + 12;
		const int32 Y = bIntro ? 12 + Index * 186 : 8 + (Index / 2) * 281;
		FString TitleName = Prefix + TEXT("Heading");
		FString BodyName = Prefix + TEXT("Body");
		FString IconName = Prefix + TEXT("Icon");
		Card.TryGetStringField(TEXT("heading_widget"), TitleName);
		Card.TryGetStringField(TEXT("body_widget"), BodyName);
		Card.TryGetStringField(TEXT("icon_widget"), IconName);
		FString IconPath, Tag;
		Card.TryGetStringField(TEXT("tag"), Tag);
		const bool bHasArt = Card.TryGetStringField(TEXT("icon"), IconPath) && !IconPath.IsEmpty();
		if (bHasArt)
		{
			UObject* Asset = LoadObject<UObject>(nullptr, *IconPath);
			if (!Asset)
			{
				UE_LOG(LogTemp, Error, TEXT("[Tutorial] Missing icon %s"), *IconPath);
				return false;
			}
			auto* Icon = D.Art(*IconName);
			const bool bTexture = Asset->IsA<UTexture2D>();
			const bool bDark = IconPath.Contains(TEXT("FrostMoon")) || IconPath.Contains(TEXT("IceMeteor"));
			if (auto* Texture = Cast<UTexture2D>(Asset))
			{
				Icon->SetBrushFromTexture(Texture);
				int32 Cell = 0;
				if (Card.TryGetNumberField(TEXT("cell"), Cell))
				{
					// Four columns and four rows of small handbook illustrations share one texture.
					if (Cell < 0 || Cell >= 16) return false;
					const FVector2f Corner(Cell % 4 * .25f, Cell / 4 * .25f);
					auto Brush = Icon->GetBrush();
					Brush.SetUVRegion(FBox2f(Corner, Corner + FVector2f(.25f, .25f)));
					Icon->SetBrush(Brush);
				}
			}
			else if (auto* Material = Cast<UMaterialInterface>(Asset)) Icon->SetBrushFromMaterial(Material);
			else return false;
			Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
			if (!bTexture)
			{
				auto* Disc = D.Box(*(Prefix + TEXT("Disc")), bDark ? Indigo : Color(TEXT("EBDDC9")), IconPath.Contains(TEXT("IceMeteor")) ? 7.f : 42.f, Color(TEXT("BE925E")), 1.f);
				Place(Page, Disc, X, Y, 84, 84);
			}
			const int32 Inset = bTexture ? 0 : 6;
			Place(Page, Icon, X + Inset, Y + Inset, 84 - 2 * Inset, 84 - 2 * Inset);
		}
		const int32 Left = X + (bHasArt ? 105 : 0);
		Place(Page, D.Text(*TitleName, *Card.GetStringField(TEXT("heading")), 23, Red), Left, Y + 1, 506, 45);
		Place(Page, D.Text(*(Prefix + TEXT("Tag")), *Tag, 16, Teal), Left, Y + 49, 545, 36);
		const FString Body = Card.GetStringField(TEXT("body"));
		Paragraph(D, Page, BodyName, Body, X, Y + 99, bIntro ? 742 : 617, bIntro ? 80 : 157);
		return true;
	}

	void KeyList(FDesigner& D, UCanvasPanel* Page, const TArray<TSharedPtr<FJsonValue>>& Controls)
	{
		Place(Page, D.Box(TEXT("KeyPanel"), Color(TEXT("DCCBB877")), 12.f, Rule, 1.f), 0, 4, 505, 546);
		int32 Index = 0;
		for (const auto& Control : Controls)
		{
			const auto& Item = Control->AsObject();
			const FString Key = FString::Printf(TEXT("GuideKey%d"), Index);
			const int32 Y = 31 + Index * 72;
			Place(Page, D.Box(*(Key + TEXT("Frame")), Indigo, 7.f), 23, Y, 168, 52);
			Place(Page, D.Text(*(Key + TEXT("Label")), *Item->GetStringField(TEXT("key")), 17, Cream, ETextJustify::Center), 26, Y + 9, 162, 36);
			Place(Page, D.Text(*(Key + TEXT("Action")), *Item->GetStringField(TEXT("action")), 17, Ink), 212, Y + 9, 285, 40);
			++Index;
		}
	}
}

bool URogueWidgetBuilder::BuildTutorialFromJson(UWidgetBlueprint* BP, const FString& Json)
{
	using namespace RogueMenuPageDesign;
	if (!BP || !BP->WidgetTree || !BP->ParentClass->IsChildOf(URogueTutorialWidgetBase::StaticClass())) return false;
	TSharedPtr<FJsonObject> Data;
	const TArray<TSharedPtr<FJsonValue>>* Chapters = nullptr;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Data) || !Data.IsValid()
		|| !Data->TryGetArrayField(TEXT("chapters"), Chapters) || Chapters->Num() != 6) return false;
	for (const auto& Value : *Chapters)
	{
		const auto& Chapter = Value->AsObject();
		const TArray<TSharedPtr<FJsonValue>>* Cards = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* Sections = nullptr;
		if (!Chapter || !Chapter->TryGetArrayField(TEXT("cards"), Cards) || Cards->IsEmpty()
			|| !Chapter->TryGetArrayField(TEXT("sections"), Sections) || Sections->Num() > 5
			|| Sections->Num() != FMath::DivideAndRoundUp(Cards->Num(), 4)) return false;
		const TArray<TSharedPtr<FJsonValue>>* Controls = nullptr;
		if (Chapter->TryGetArrayField(TEXT("controls"), Controls) && (Cards->Num() > 3 || Controls->Num() > 7)) return false;
	}

	FDesigner D(BP);
	auto* Page = MoonlitPage(D);
	if (!Page) return false;
	Place(Page, D.Text(TEXT("TitleText"), *Data->GetStringField(TEXT("title")), 35, Cream, ETextJustify::Left, true), 157, 33, 308, 80);
	Place(Page, D.Text(TEXT("GuideHint"), TEXT("从第一波到天空之境"), 17, Faded), 471, 53, 740, 44);
	Place(Page, D.Button(TEXT("CloseButton"), TEXT("CloseButtonLabel"), TEXT("返回主菜单   Esc"), 17), 1640, 41, 214, 58);
	Place(Page, D.Box(TEXT("HeaderLine"), Color(TEXT("EEC8956C"))), 68, 120, 1784, 1);
	Place(Page, D.Art(TEXT("GuidePaper"), TEXT("touhou_panel_paper"), 1.f, .16f), 398, 142, 1468, 816);
	auto* ChaptersView = D.Widget<UWidgetSwitcher>(TEXT("ChapterSwitcher"));
	Place(Page, ChaptersView, 467, 188, 1330, 732);
	for (int32 I = 0; I < Chapters->Num(); ++I)
	{
		const auto& Chapter = (*Chapters)[I]->AsObject();
		const FString Prefix = FString::Printf(TEXT("Chapter%d"), I);
		const FString Label = FString::Printf(TEXT("%02d     %s"), I + 1, *Chapter->GetStringField(TEXT("nav")));
		auto* Button = D.Button(*(Prefix + TEXT("Button")), *(Prefix + TEXT("ButtonLabel")), *Label, 20, I == 0 ? Red : Indigo);
		Place(Page, Button, 70, 161 + 80 * I, 292, 64);
		auto* Sheet = D.Widget<UCanvasPanel>(*(Prefix + TEXT("Sheet")));
		ChaptersView->AddChild(Sheet);
		auto* Title = D.Text(*(Prefix + TEXT("Title")), *Chapter->GetStringField(TEXT("title")), 30, Red, ETextJustify::Left, true);
		Title->SetLineHeightPercentage(1.f);
		Place(Sheet, Title, 10, 1, 610, 61);
		Place(Sheet, D.Text(*(Prefix + TEXT("Hint")), *Chapter->GetStringField(TEXT("hint")), 17, RogueTutorialDesign::Teal), 12, 76, 1300, 41);
		Place(Sheet, D.Box(*(Prefix + TEXT("Rule")), RogueTutorialDesign::Rule), 10, 122, 1306, 1);
		const auto& Sections = Chapter->GetArrayField(TEXT("sections"));
		const auto& Cards = Chapter->GetArrayField(TEXT("cards"));
		const TArray<TSharedPtr<FJsonValue>>* Keys = nullptr;
		const bool bIntro = Chapter->TryGetArrayField(TEXT("controls"), Keys);
		auto* Pages = D.Widget<UWidgetSwitcher>(*(Prefix + TEXT("Pages")));
		Place(Sheet, Pages, 0, 148, 1330, 579);
		for (int32 Section = 0; Section < Sections.Num(); ++Section)
		{
			const FString Name = Prefix + FString::Printf(TEXT("Section%d"), Section);
			if (Sections.Num() > 1)
			{
				auto* Tab = D.Button(*Name, *(Name + TEXT("Label")), *Sections[Section]->AsString(), 16, Red);
				const int32 Width = Sections.Num() == 2 ? 196 : 142;
				Place(Sheet, Tab, 1325 - (Sections.Num() - Section) * (Width + 10), 6, Width, 50);
			}
			auto* Grid = D.Widget<UCanvasPanel>(*(Name + TEXT("Grid")));
			Pages->AddChild(Grid);
			if (bIntro)
			{
				RogueTutorialDesign::KeyList(D, Grid, *Keys);
			}
			else
			{
				Place(Grid, D.Box(*(Name + TEXT("VLine")), RogueTutorialDesign::Rule), 662, 9, 1, 522);
				Place(Grid, D.Box(*(Name + TEXT("HLine")), RogueTutorialDesign::Rule), 12, 269, 1300, 1);
			}
			for (int32 J = 0; J < 4 && Section * 4 + J < Cards.Num(); ++J)
			{
				const int32 Id = Section * 4 + J;
				if (!RogueTutorialDesign::Entry(D, Grid, *Cards[Id]->AsObject(),
					Prefix + FString::Printf(TEXT("Card%d"), Id), J, bIntro)) return false;
			}
		}
	}
	Place(Page, D.Text(TEXT("GuideShortcuts"), TEXT("1 – 6  选章      ↑ ↓  切换章节      ← →  或滚轮翻页"), 16, Faded), 72, 986, 1050, 43);
	Place(Page, D.Button(TEXT("PreviousPageButton"), TEXT("PreviousPageLabel"), TEXT("Q   上一页"), 17), 1384, 975, 165, 54);
	Place(Page, D.Text(TEXT("PageNumberText"), TEXT("01 / 11"), 18, Gold, ETextJustify::Center), 1555, 985, 127, 42);
	Place(Page, D.Button(TEXT("NextPageButton"), TEXT("NextPageLabel"), TEXT("下一页   E"), 17), 1688, 975, 165, 54);
	return D.Finish();
}
