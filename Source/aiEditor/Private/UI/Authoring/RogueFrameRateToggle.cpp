#include "RogueWidgetBuilder.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "WidgetBlueprint.h"

bool URogueWidgetBuilder::AddFrameRateToggle(UWidgetBlueprint* BP)
{
    UWidgetTree* Tree = BP ? BP->WidgetTree : nullptr;
    if (!Tree) return false;
    auto* Body = Cast<UCanvasPanel>(Tree->FindWidget(TEXT("RestyledBody")));
    auto* Original = Cast<UButton>(Tree->FindWidget(TEXT("Button_Row3Main")));
    auto* Label = Cast<UTextBlock>(Tree->FindWidget(TEXT("Text_Label4")));
    auto* Value = Cast<UTextBlock>(Tree->FindWidget(TEXT("Text_Value3")));
    if (!Body || !Original || !Label || !Value) return false;
    if (Tree->FindWidget(TEXT("Button_FrameRate"))) return Tree->FindWidget(TEXT("Text_Value6")) != nullptr;
    BP->Modify();
    Tree->Modify();
    Body->Modify();
    // Retain button names and the original Blueprint event graph. Row 5 is music.
    const int32 Order[] = {0,5,1,2,3,4};
    const float Start = 106, Spacing = 66;
    for (int32 I=0; I<6; ++I)
    {
        const int32 Row=Order[I];
        const FString Suffix = FString::FromInt(Row);
        const FString Prefix = Row==5 ? TEXT("Button_Music") : TEXT("Button_Row") + Suffix;
        auto Move = [&](const FString& Name, float DY)
        {
            auto* Widget=Tree->FindWidget(FName(*Name));
            auto* Slot=Widget ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr;
            if (!Slot || Widget->GetParent()!=Body) return false;
            Slot->Modify();
            Slot->SetPosition(FVector2D(Slot->GetPosition().X,Start+I*Spacing+DY));
            return true;
        };
        if (!Move(TEXT("Text_Label")+Suffix,12)) return false;
        if (Row==3) { if (!Move(Prefix+TEXT("Main"),0)) return false; }
        else if (!Move(Prefix+TEXT("Minus"),0) || !Move(Prefix+TEXT("Plus"),0) || !Move(TEXT("Text_Value")+Suffix,12)) return false;
    }
    auto CopyText = [&](UTextBlock* Source, const TCHAR* Name, const TCHAR* Content)
    {
        auto* Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),FName(Name));
        Text->SetFont(Source->GetFont());
        Text->SetColorAndOpacity(Source->GetColorAndOpacity());
        Text->SetJustification(Source==Value ? ETextJustify::Center : ETextJustify::Left);
        Text->SetText(FText::FromString(Content));
        return Text;
    };
    auto* Title = CopyText(Label,TEXT("Text_Label6"),TEXT("显示当前帧率"));
    auto* Switch = Tree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("Button_FrameRate"));
    Switch->SetStyle(Original->GetStyle());
    Switch->SetBackgroundColor(Original->GetBackgroundColor());
    Switch->SetColorAndOpacity(Original->GetColorAndOpacity());
    auto* Inner = CastChecked<UButtonSlot>(Switch->AddChild(CopyText(Value,TEXT("Text_Value6"),TEXT("关闭"))));
    Inner->SetHorizontalAlignment(HAlign_Center);
    Inner->SetVerticalAlignment(VAlign_Center);
    auto Attach = [&](UWidget* NewWidget, UWidget* Template, float Y)
    {
        auto* Slot = Body->AddChildToCanvas(NewWidget);
        Slot->SetLayout(CastChecked<UCanvasPanelSlot>(Template->Slot)->GetLayout());
        Slot->SetPosition(FVector2D(Slot->GetPosition().X,Y));
    };
    Attach(Title,Label,Start+6*Spacing+12);
    Attach(Switch,Original,Start+6*Spacing);
    if (auto* Hint=Cast<UTextBlock>(Tree->FindWidget(TEXT("SettingsHint"))))
        Hint->SetText(FText::FromString(TEXT("帧率显示在屏幕右上角，可随时开关。")));
    BP->OnVariableAdded(Title->GetFName());
    BP->OnVariableAdded(Switch->GetFName());
    BP->OnVariableAdded(Switch->GetContent()->GetFName());
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
    return true;
}
