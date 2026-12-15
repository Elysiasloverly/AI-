#include "RogueWidgetBuilder.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "WidgetBlueprint.h"

namespace
{
UTextBlock* AddMenuLabel(UWidgetBlueprint* BP, const UTextBlock* Source, FName Name, const TCHAR* Content)
{
    auto* Text = BP->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
    Text->SetFont(Source->GetFont());
    Text->SetColorAndOpacity(Source->GetColorAndOpacity());
    Text->SetText(FText::FromString(Content));
    BP->OnVariableAdded(Name);
    return Text;
}

UButton* AddMatchingButton(UWidgetBlueprint* BP, UCanvasPanel* Body, UButton* Source,
                           FName Name, FName LabelName, const TCHAR* Caption)
{
    auto* Label = Cast<UTextBlock>(Source->GetContent());
    auto* Slot = Cast<UCanvasPanelSlot>(Source->Slot);
    if (!Label || !Slot) return nullptr;
    auto* Button = BP->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
    Button->SetStyle(Source->GetStyle());
    Button->SetBackgroundColor(Source->GetBackgroundColor());
    Button->SetColorAndOpacity(Source->GetColorAndOpacity());
    auto* Text = AddMenuLabel(BP, Label, LabelName, Caption);
    Text->SetJustification(ETextJustify::Center);
    auto* Content = CastChecked<UButtonSlot>(Button->AddChild(Text));
    Content->SetHorizontalAlignment(HAlign_Center);
    Content->SetVerticalAlignment(VAlign_Center);
    Body->AddChildToCanvas(Button)->SetLayout(Slot->GetLayout());
    BP->OnVariableAdded(Name);
    return Button;
}

bool PlaceMenuRow(UWidgetTree* Tree, UCanvasPanel* Body, FName Name, float Y, float Height = 0)
{
    auto* Widget = Tree->FindWidget(Name);
    auto* Slot = Widget ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr;
    if (!Slot || Widget->GetParent() != Body) return false;
    Slot->Modify();
    Slot->SetPosition(FVector2D(Slot->GetPosition().X, Y));
    if (Height > 0) Slot->SetSize(FVector2D(Slot->GetSize().X, Height));
    return true;
}
}

bool URogueWidgetBuilder::AddPauseMainMenuButton(UWidgetBlueprint* BP)
{
    UWidgetTree* Tree = BP ? BP->WidgetTree : nullptr;
    if (!Tree) return false;
    auto* Body = Cast<UCanvasPanel>(Tree->FindWidget(TEXT("RestyledBody")));
    auto* Settings = Cast<UButton>(Tree->FindWidget(TEXT("Button_Settings")));
    if (!Body || !Settings) return false;
    if (Tree->FindWidget(TEXT("MainMenuButton"))) return Tree->FindWidget(TEXT("Text_MainMenu")) != nullptr;
    BP->Modify();
    Tree->Modify();
    Body->Modify();
    if (!AddMatchingButton(BP, Body, Settings, TEXT("MainMenuButton"), TEXT("Text_MainMenu"), TEXT("返回主界面"))) return false;
    const FName Buttons[] = {TEXT("Button_Resume"), TEXT("Button_Settings"), TEXT("MainMenuButton"), TEXT("Button_Quit")};
    for (int32 I = 0; I < UE_ARRAY_COUNT(Buttons); ++I)
        if (!PlaceMenuRow(Tree, Body, Buttons[I], 110 + I*72)) return false;
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
    return true;
}

// Keep the original entry point for existing editor scripts and extend the same settings panel.
bool URogueWidgetBuilder::AddFrameRateToggle(UWidgetBlueprint* BP)
{
    UWidgetTree* Tree = BP ? BP->WidgetTree : nullptr;
    if (!Tree) return false;
    auto* Body = Cast<UCanvasPanel>(Tree->FindWidget(TEXT("RestyledBody")));
    auto* Original = Cast<UButton>(Tree->FindWidget(TEXT("Button_Row3Main")));
    auto* Label = Cast<UTextBlock>(Tree->FindWidget(TEXT("Text_Label4")));
    if (!Body || !Original || !Label || !Cast<UCanvasPanelSlot>(Label->Slot)) return false;
    const FName Toggles[] = {TEXT("Button_FrameRate"), TEXT("Button_DamagePerSecond"), TEXT("Button_SkillIcons")};
    const TCHAR* Titles[] = {TEXT("显示当前帧率"), TEXT("显示秒伤"), TEXT("显示右下角技能图标")};
    BP->Modify();
    Tree->Modify();
    Body->Modify();
    for (int32 I = 0; I < UE_ARRAY_COUNT(Toggles); ++I)
    {
        const FName Title(*FString::Printf(TEXT("Text_Label%d"), 6+I));
        const FName Value(*FString::Printf(TEXT("Text_Value%d"), 6+I));
        if (Tree->FindWidget(Toggles[I]))
        {
            if (!Tree->FindWidget(Title) || !Tree->FindWidget(Value)) return false;
            continue;
        }
        auto* Text = AddMenuLabel(BP, Label, Title, Titles[I]);
        Text->SetJustification(ETextJustify::Left);
        Body->AddChildToCanvas(Text)->SetLayout(CastChecked<UCanvasPanelSlot>(Label->Slot)->GetLayout());
        if (!AddMatchingButton(BP, Body, Original, Toggles[I], Value, I == 0 ? TEXT("关闭") : TEXT("开启"))) return false;
    }
    // Keep the original graph's row IDs. Music follows sound, then graphics and the HUD preferences.
    const int32 Order[] = {0,5,1,2,3,4,6,7,8};
    for (int32 I = 0; I < UE_ARRAY_COUNT(Order); ++I)
    {
        const int32 Row = Order[I];
        const float Y = 100 + 53*I;
        const FString Suffix = FString::FromInt(Row);
        if (!PlaceMenuRow(Tree, Body, FName(*(TEXT("Text_Label")+Suffix)), Y+9)) return false;
        if (Row == 3 || Row >= 6)
        {
            const FName Button = Row == 3 ? FName(TEXT("Button_Row3Main")) : Toggles[Row-6];
            if (!PlaceMenuRow(Tree, Body, Button, Y, 46)) return false;
        }
        else
        {
            const FString Prefix = Row == 5 ? TEXT("Button_Music") : TEXT("Button_Row")+Suffix;
            if (!PlaceMenuRow(Tree, Body, FName(*(Prefix+TEXT("Minus"))), Y, 46)
                || !PlaceMenuRow(Tree, Body, FName(*(Prefix+TEXT("Plus"))), Y, 46)
                || !PlaceMenuRow(Tree, Body, FName(*(TEXT("Text_Value")+Suffix)), Y+9)) return false;
        }
    }
    if (!PlaceMenuRow(Tree, Body, TEXT("Text_Status"), 588)) return false;
    if (auto* Hint = Cast<UTextBlock>(Tree->FindWidget(TEXT("SettingsHint"))))
        Hint->SetText(FText::FromString(TEXT("音量和界面开关即时生效，自动保存。")));
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
    return true;
}
