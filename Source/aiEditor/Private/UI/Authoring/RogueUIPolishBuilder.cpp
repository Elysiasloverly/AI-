#include "RogueUIPolishBuilder.h"
#include "RogueMenuPageDesign.h"
#include "Components/ButtonSlot.h"
#include "UI/RogueWidgetAuthoring.h"
#include "Blueprint/WidgetTree.h"
#include "WidgetBlueprint.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/RichTextBlock.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Fonts/CompositeFont.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "AssetToolsModule.h"
#include "Factories/FontFactory.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
namespace RogueUIPolish
{
    const FLinearColor Ink(.045f,.063f,.10f,1),Muted(.20f,.24f,.29f,1),Red(.48f,.075f,.09f,1),Paper(.97f,.945f,.89f,1);
    using RogueWidgetAuthoring::Finish;
    template<typename T> T* Get(UWidgetBlueprint* BP, const TCHAR* Name)
    {
        return RogueWidgetAuthoring::FindOrCreate<T>(BP, Name);
    }
    void Place(UCanvasPanel* C,UWidget* W,FVector2D P,FVector2D S,FAnchors A=FAnchors(0),FVector2D Align=FVector2D::ZeroVector)
    {W->RemoveFromParent();auto* CS=C->AddChildToCanvas(W);CS->SetAnchors(A);CS->SetAlignment(Align);CS->SetPosition(P);CS->SetSize(S);}
    UTextBlock* Text(UWidgetBlueprint* BP,UFont* Font,const TCHAR* Name,const FString& Value,int32 Size,FLinearColor Color,bool Bold=false)
    {auto* T=Get<UTextBlock>(BP,Name);T->SetText(FText::FromString(Value));T->SetFont(FSlateFontInfo(Font,Size,Bold?TEXT("Semibold"):TEXT("Regular")));T->SetColorAndOpacity(Color);T->SetShadowOffset(FVector2D::ZeroVector);T->SetVisibility(ESlateVisibility::HitTestInvisible);return T;}
    bool InsideButton(UWidget* W){for(auto* P=W->GetParent();P;P=P->GetParent())if(Cast<UButton>(P))return true;return false;}
}
void URogueUIPolishBuilder::ConfigureMenuBackdrop(UMaterial* Material)
{
    if(!Material)return;
    // Set the real shading-model bitfield too; changing the legacy enum through reflection alone can leave DefaultLit cached.
    Material->Modify();Material->SetShadingModel(MSM_Unlit);Material->PostEditChange();Material->MarkPackageDirty();
}
UFont* URogueUIPolishBuilder::MakeFont(const FString& Name,UFontFace* Regular,UFontFace* Semibold)
{
    if(!Regular||!Semibold||!Name.StartsWith(TEXT("F_Baka")))return nullptr;
    const FString Path=TEXT("/Game/UMG/Fonts/")+Name+TEXT(".")+Name;auto* Font=LoadObject<UFont>(nullptr,*Path);
    if(!Font)Font=Cast<UFont>(FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get().CreateAsset(Name,TEXT("/Game/UMG/Fonts"),UFont::StaticClass(),NewObject<UFontFactory>()));
    if(!Font)return nullptr;Font->Modify();Font->FontCacheType=EFontCacheType::Runtime;auto& C=Font->CompositeFont;C.DefaultTypeface.Fonts.Reset();C.SubTypefaces.Reset();C.FallbackTypeface.Typeface.Fonts.Reset();
    for(FName Weight:{FName(TEXT("Regular")),FName(TEXT("Semibold")),FName(TEXT("Bold"))}){auto& E=C.DefaultTypeface.Fonts.AddDefaulted_GetRef();E.Name=Weight;E.Font=FFontData(Weight==TEXT("Regular")?Regular:Semibold);}
    if(auto* Fallback=LoadObject<UFontFace>(nullptr,TEXT("/Engine/EngineFonts/Faces/DroidSansFallback.DroidSansFallback"))){auto& E=C.FallbackTypeface.Typeface.Fonts.AddDefaulted_GetRef();E.Name=TEXT("Regular");E.Font=FFontData(Fallback);}
    C.FallbackTypeface.ScalingFactor=1;Font->MarkPackageDirty();return Font;
}
bool URogueUIPolishBuilder::PolishTypography(UWidgetBlueprint* BP,UFont* Body,UFont* Heading)
{
    using namespace RogueUIPolish;if(!BP||!BP->WidgetTree||!Body||!Heading)return false;BP->Modify();BP->WidgetTree->Modify();TArray<UWidget*> Widgets;BP->WidgetTree->GetAllWidgets(Widgets);
    const FString Page=BP->GetName();
    for(auto* W:Widgets)
    {
        if(auto* T=Cast<UTextBlock>(W))
        {
            T->Modify();auto F=T->GetFont();F.FontObject=Body;F.TypefaceFontName=TEXT("Regular");F.LetterSpacing=0;
            const FString N=T->GetName();const bool Button=InsideButton(T);
            const bool Title=N.Contains(TEXT("Title"))||N==TEXT("Text_Header")||N==TEXT("HeaderText");
            const bool Card=Page.Contains(TEXT("Card"))||Page.Contains(TEXT("TreeNode"));
            if(Title){F.TypefaceFontName=TEXT("Semibold");if(!Card&&F.Size>=26)F.FontObject=Heading;}
            if(Button&&(!Card||Title)&&!N.Contains(TEXT("Desc")))F.TypefaceFontName=TEXT("Semibold");
            // Badge/damage text keeps its deliberate compact sizes. Improve long-copy metrics without scaling whole pages.
            if(N.Contains(TEXT("Desc"))||N.Contains(TEXT("TutorialText"))){F.Size=FMath::Max(F.Size,Card?18:19);T->SetLineHeightPercentage(1.22f);}
            if(Page.Contains(TEXT("Tutorial"))&&N.EndsWith(TEXT("Body")))T->SetLineHeightPercentage(1.2f);
            T->SetFont(F);
            if(Card||Button||Page.Contains(TEXT("Menu"))||Page.Contains(TEXT("Tutorial")))T->SetShadowOffset(FVector2D::ZeroVector);
        }
        else if(auto* Edit=Cast<UEditableTextBox>(W))
        {Edit->Modify();auto& Font=Edit->WidgetStyle.TextStyle.Font;Font.FontObject=Body;Font.TypefaceFontName=TEXT("Regular");Font.LetterSpacing=0;}
    }
    if(Page==TEXT("WBP_UpgradeTree"))if(auto* Root=Cast<UCanvasPanel>(BP->WidgetTree->RootWidget))
    {auto* Veil=Get<UBorder>(BP,TEXT("MenuPageVeil"));Veil->SetBrushColor(FLinearColor(.035f,.05f,.09f,.9f));Veil->SetVisibility(ESlateVisibility::HitTestInvisible);Place(Root,Veil,FVector2D::ZeroVector,FVector2D::ZeroVector,FAnchors(0,0,1,1));CastChecked<UCanvasPanelSlot>(Veil->Slot)->SetZOrder(-2);}
    return Finish(BP);
}
bool URogueUIPolishBuilder::BuildMainMenu(UWidgetBlueprint* BP,UFont* Body,UFont* Heading,UTexture2D* Logo)
{
    using namespace RogueMenuPageDesign;
    if (!BP || !BP->WidgetTree || !Body || !Heading || !Logo) return false;
    UTexture2D* Marks = LoadObject<UTexture2D>(nullptr,
        TEXT("/Game/GameAssets/ArtDirection/MenuStory/Textures/T_DawnInk.T_DawnInk"));
    auto* Ambient = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/GameAssets/ArtDirection/MenuStory/Materials/M_MenuPetals.M_MenuPetals"));
    if (!Marks || !Ambient) return false;

    // Preserve the six existing action widgets and any authored text, bindings and graph nodes.
    const TCHAR* Names[] = { TEXT("SinglePlayerButton"), TEXT("MultiplayerButton"), TEXT("SkillTreeButton"),
        TEXT("TutorialButton"), TEXT("SettingsButton"), TEXT("QuitButton") };
    for (const TCHAR* Name : Names)
        if (!Cast<UButton>(BP->WidgetTree->FindWidget(Name))) return false;
    UTextBlock* Line = Cast<UTextBlock>(BP->WidgetTree->FindWidget(TEXT("SubtitleText")));
    const FText Quote = Line ? Line->GetText() : FText::GetEmpty();

    FDesigner D(BP);
    D.Body = Body;
    D.Display = Heading;
    // Match the actual camera gate; the viewport includes black bars at other aspect ratios.
    auto* Root = D.Root();
    auto* Scale = D.Widget<UScaleBox>(TEXT("MenuFit"));
    Scale->SetStretch(EStretch::ScaleToFit);
    Fill(Root, Scale);
    auto* Size = D.Widget<USizeBox>(TEXT("MenuFrame"));
    Size->SetWidthOverride(1920);
    Size->SetHeightOverride(1080);
    Scale->AddChild(Size);
    auto* Frame = D.Widget<UCanvasPanel>(TEXT("MenuPanelCanvas"));
    Size->AddChild(Frame);
    auto* Petals = D.Widget<UImage>(TEXT("MenuAmbientPetals"));
    Petals->SetBrushFromMaterial(Ambient);
    Petals->SetVisibility(ESlateVisibility::HitTestInvisible);
    Petals->SetRenderOpacity(.75f);
    Fill(Frame, Petals);
    auto* Content = D.Widget<UCanvasPanel>(TEXT("MenuContent"));
    Place(Frame, Content, 90, 0, 576, 1080);

    // Pixel regions in the 1536 x 768 ink sheet. UI strings stay editable in the designer.
    auto Brush = [Marks](int X, int Y, int W, int H, FLinearColor Tint)
    {
        FSlateBrush Result = RogueWidgetAuthoring::ImageBrush(Marks, FVector2D(W, H));
        Result.SetUVRegion(FBox2f(FVector2f(X / 1536.f, Y / 768.f), FVector2f((X + W) / 1536.f, (Y + H) / 768.f)));
        Result.TintColor = Tint;
        return Result;
    };
    auto Art = [&D](UCanvasPanel* Parent, const TCHAR* Name, const FSlateBrush& Paint,
                    float X, float Y, float Width, float Height)
    {
        auto* Image = D.Widget<UImage>(Name);
        Image->SetVisibility(ESlateVisibility::HitTestInvisible);
        Image->SetColorAndOpacity(FLinearColor::White);
        Image->SetBrush(Paint);
        Place(Parent, Image, X, Y, Width, Height);
    };
    auto Letters = [](UTextBlock* T, int Tracking)
    {
        auto F = T->GetFont();
        F.LetterSpacing = Tracking;
        T->SetFont(F);
        T->SetMinDesiredWidth(0);
    };
    const FLinearColor Navy = Color(TEXT("18364D"));
    const FLinearColor Lacquer = Color(TEXT("A43633"));
    const FLinearColor Tea = Color(TEXT("926443"));
    const FLinearColor Snow = Color(TEXT("FFFAED"));
    Art(Content, TEXT("Image_GameLogo"), RogueWidgetAuthoring::ImageBrush(Logo, FVector2D(552,276)), 12, 48, 552, 276);
    Art(Content, TEXT("MenuChapterLine"), Brush(0,480,1280,100,Tea), 40, 280, 496, 39);
    auto* Stamp = D.Text(TEXT("MenuSeasonTitle"), TEXT("霜华序章"), 24, Lacquer, ETextJustify::Center, true);
    Letters(Stamp, 265);
    Place(Content, Stamp, 150, 277, 276, 54);

    const FVector2D Positions[] = {{32,383}, {32,486}, {32,581}, {32,676}, {39,808}, {286,808}};
    const FVector2D Sizes[] = {{512,96}, {512,88}, {512,88}, {512,88}, {240,70}, {252,70}};
    const TCHAR* Captions[] = {TEXT("单人游戏"), TEXT("多人游戏"), TEXT("升级树"),
                               TEXT("教程说明"), TEXT("设置"), TEXT("退出游戏")};
    for (int32 I=0; I<UE_ARRAY_COUNT(Names); ++I)
    {
        const bool Primary = I==0, Small = I>=4;
        const FVector2D P = Positions[I], S = Sizes[I];
        auto* Button = D.Widget<UButton>(Names[I]);
        Button->SetVisibility(ESlateVisibility::Visible);
        Button->SetCursor(EMouseCursor::Hand);
        Button->SetBackgroundColor(FLinearColor::White);
        Button->SetColorAndOpacity(FLinearColor::White);
        FButtonStyle Style = Button->GetStyle();
        // Transparent gaps in the brush stroke are still part of the button's hit rectangle.
        auto Stroke = [&](FLinearColor Tint){return Brush(0, 0, 1440, 264, Tint);};
        Style.SetNormal(Stroke(Primary ? Color(TEXT("B23B35")) : FLinearColor::Transparent));
        Style.SetHovered(Stroke(Primary ? Color(TEXT("CB4836")) : FLinearColor(.75f,.56f,.345f,.35f)));
        Style.SetPressed(Stroke(Primary ? Color(TEXT("902C2E")) : FLinearColor(.65f,.37f,.22f,.46f)));
        Style.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0,2,0,0));
        Button->SetStyle(Style);
        auto* Row = D.Widget<UCanvasPanel>(*FString::Printf(TEXT("MenuActionBody%d"), I));
        auto* Slot = CastChecked<UButtonSlot>(Button->AddChild(Row));
        Slot->SetPadding(FMargin(0));
        Slot->SetHorizontalAlignment(HAlign_Fill);
        Slot->SetVerticalAlignment(VAlign_Fill);
        const float IconSize = Small ? 33 : 42;
        Art(Row, *FString::Printf(TEXT("MenuGlyph%d"), I), Brush(I*192, 276, 192, 192, Primary ? Snow : Navy),
            Small ? (I==4 ? 51 : 32) : 74, (S.Y-IconSize)/2, IconSize, IconSize);
        auto* Text = D.Text(*(FString(Names[I])+TEXT("Label")), Captions[I], Small ? 19 : Primary ? 30 : 28,
            Primary ? Snow : Navy, ETextJustify::Center, true);
        Letters(Text, Small ? 55 : I==2 ? 300 : 145);
        Place(Row, Text, Small ? (I==4 ? 88 : 70) : 119, (S.Y-(Small ? 40 : 58))*.5,
            Small ? (I==4 ? 85 : 136) : 274, Small ? 46 : 66);
        if (!Small)
            Art(Row, *FString::Printf(TEXT("MenuPointer%d"),I), Brush(1152,276,192,192,Primary ? Snow : Lacquer),
                409,(S.Y-27)/2,27,27);
        Place(Content,Button,P.X,P.Y,S.X,S.Y);
        if (I>0 && !Small)
            Art(Content, *FString::Printf(TEXT("MenuUnderline%d"),I), Brush(0,592,1280,32,Color(TEXT("8F7759"))),
                65, P.Y+S.Y-3, 446, 11);
    }
    Art(Content, TEXT("MenuDivider"), Brush(1344,276,192,192,Tea), 271,826,34,34);
    auto* Note = D.Text(TEXT("SubtitleText"), TEXT(""), 17, Color(TEXT("425869")), ETextJustify::Center);
    Note->SetText(Quote);
    Note->SetFont(FSlateFontInfo(Body, 17, TEXT("Regular")));
    Place(Content, Note, 8, 930, 560, 44);
    auto* Hint = D.Text(TEXT("HintText"), TEXT(""), 17, Lacquer, ETextJustify::Center);
    Hint->SetAutoWrapText(true);
    Place(Content, Hint, 16, 982, 544, 86);
    // Retain the legacy graph target, even though the title now comes from the logo.
    auto* Title = D.Widget<UTextBlock>(TEXT("TitleText"));
    Title->SetVisibility(ESlateVisibility::Collapsed);
    Place(Content, Title, 0, 0, 1, 1);
    return D.Finish();
}
