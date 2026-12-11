#include "RogueUIPolishBuilder.h"
#include "../RogueWidgetAuthoring.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

bool URogueUIPolishBuilder::AddDamagePerSecond(UWidgetBlueprint* BP)
{
    if(!BP || BP->GetName()!=TEXT("WBP_KillFeedback") || !BP->WidgetTree)return false;
    if(BP->WidgetTree->FindWidget(TEXT("CurrentDPSText")))return true;
    auto* Seal=Cast<UBorder>(BP->WidgetTree->FindWidget(TEXT("SpiritSeal")));
    auto* OldSlot=Seal?Cast<UCanvasPanelSlot>(Seal->Slot):nullptr;
    auto* Root=OldSlot?Cast<UCanvasPanel>(Seal->GetParent()):nullptr;
    if(!Root)return false;
    BP->Modify();BP->WidgetTree->Modify();Seal->Modify();
    const auto Anchors=OldSlot->GetAnchors();const auto Alignment=OldSlot->GetAlignment();
    const auto Position=OldSlot->GetPosition();const auto Size=OldSlot->GetSize();const int32 Order=OldSlot->GetZOrder();
    const auto Brush=Seal->Background;
    auto* Chain=Cast<UTextBlock>(BP->WidgetTree->FindWidget(TEXT("ChainText")));
    Seal->RemoveFromParent();
    auto* Dock=BP->WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("CombatStatsDock"));
    auto* DockSlot=Root->AddChildToCanvas(Dock);
    DockSlot->SetAnchors(Anchors);DockSlot->SetAlignment(Alignment);DockSlot->SetPosition(Position);
    DockSlot->SetAutoSize(true);DockSlot->SetZOrder(Order);

    auto* DPSSize=BP->WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("DPSPanelSize"));
    DPSSize->SetWidthOverride(Size.X);DPSSize->SetHeightOverride(38);
    Dock->AddChildToVerticalBox(DPSSize)->SetPadding(FMargin(0,0,0,6));
    auto* Panel=BP->WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("DPSPanel"));
    Panel->SetBrush(Brush);Panel->SetPadding(FMargin(14,5));DPSSize->AddChild(Panel);
    auto* Text=BP->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),TEXT("CurrentDPSText"));
    if(Chain){auto Font=Chain->GetFont();Font.Size=18;Text->SetFont(Font);}
    Text->SetColorAndOpacity(FLinearColor(.71f,.90f,.95f,1));
    Text->SetText(FText::FromString(TEXT("当前秒伤  0")));Text->SetJustification(ETextJustify::Right);
    Panel->AddChild(Text);

    // 原退治面板的控件、样式与事件图保留，只给它保留原来的固定尺寸。
    auto* KillSize=BP->WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("KillFeedbackSize"));
    KillSize->SetWidthOverride(Size.X);KillSize->SetHeightOverride(Size.Y);
    Dock->AddChildToVerticalBox(KillSize);KillSize->AddChild(Seal);
    return RogueWidgetAuthoring::Finish(BP);
}
