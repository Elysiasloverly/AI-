#pragma once

#include "RogueWidgetBuilder.h"
#include "UI/RogueWidgetAuthoring.h"
#include "Blueprint/WidgetTree.h"
#include "Animation/WidgetAnimation.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "Fonts/SlateFontInfo.h"
#include "WidgetBlueprint.h"

namespace RogueMenuPageDesign
{
	inline FLinearColor Color(const TCHAR* Hex) { return FColor::FromHex(Hex); }
	const FLinearColor Cream = Color(TEXT("FFF2DE"));
	const FLinearColor Faded = Color(TEXT("C8CDE1"));
	const FLinearColor Gold = Color(TEXT("F7CF92"));
	const FLinearColor Ink = Color(TEXT("30293A"));
	const FLinearColor Red = Color(TEXT("9D3043"));
	const FLinearColor Indigo = Color(TEXT("292F48"));

	inline void Place(UCanvasPanel* Canvas, UWidget* W, double X, double Y, double Width, double Height)
	{
		UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(W);
		Slot->SetPosition(FVector2D(X, Y));
		Slot->SetSize(FVector2D(Width, Height));
	}

	inline void Fill(UCanvasPanel* Canvas, UWidget* W, FMargin Inset = FMargin(0))
	{
		UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(W);
		Slot->SetAnchors(FAnchors(0, 0, 1, 1));
		Slot->SetOffsets(Inset);
	}

	struct FDesigner
	{
		UWidgetBlueprint* BP;
		UFont* Body = URogueWidgetBuilder::GetOrCreateProjectFont();
		UFont* Display = LoadObject<UFont>(nullptr, TEXT("/Game/UMG/Fonts/F_BakaDisplay.F_BakaDisplay"));

		explicit FDesigner(UWidgetBlueprint* InBP) : BP(InBP)
		{
			BP->Modify();
			BP->WidgetTree->Modify();
		}

		template<typename T>
		T* Widget(const TCHAR* Name)
		{
			T* Result = RogueWidgetAuthoring::FindOrCreate<T>(BP, Name, true);
			Result->RemoveFromParent();
			if constexpr (TIsDerivedFrom<T, UPanelWidget>::Value) Result->ClearChildren();
			Result->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			Result->SetRenderOpacity(1.f);
			return Result;
		}

		bool Finish()
		{
			// UE tracks a stable GUID per designer widget, including non-variable decorations.
			TArray<UWidget*> Current;
			BP->WidgetTree->GetAllWidgets(Current);
			TSet<FName> Present;
			for (UWidget* Item : Current)
			{
				const FName Name = Item->GetFName();
				Present.Add(Name);
				if (!BP->WidgetVariableNameToGuidMap.Contains(Name)) BP->OnVariableAdded(Name);
			}
			for (const auto& Animation : BP->Animations)
				if (Animation) Present.Add(Animation->GetFName());
			TArray<FName> Previous;
			BP->WidgetVariableNameToGuidMap.GenerateKeyArray(Previous);
			for (FName Old : Previous)
				if (!Present.Contains(Old)) BP->OnVariableRemoved(Old);
			return RogueWidgetAuthoring::Finish(BP);
		}

		UCanvasPanel* Root()
		{
			auto* Canvas = Widget<UCanvasPanel>(TEXT("RootCanvas"));
			BP->WidgetTree->RootWidget = Canvas;
			return Canvas;
		}

		UTextBlock* Text(const TCHAR* Name, const TCHAR* Caption, int32 Size, FLinearColor Tint,
			ETextJustify::Type Align = ETextJustify::Left, bool bHeading = false)
		{
			auto* Label = Widget<UTextBlock>(Name);
			Label->SetText(FText::FromString(Caption));
			Label->SetFont(FSlateFontInfo(bHeading && Display ? Display : Body, Size, bHeading ? TEXT("Regular") : TEXT("Semibold")));
			Label->SetColorAndOpacity(Tint);
			Label->SetShadowOffset(FVector2D::ZeroVector);
			Label->SetAutoWrapText(false);
			Label->SetWrapTextAt(0.f);
			Label->SetJustification(Align);
			Label->SetClipping(EWidgetClipping::ClipToBounds);
			Label->SetVisibility(ESlateVisibility::HitTestInvisible);
			return Label;
		}

		UBorder* Box(const TCHAR* Name, FLinearColor Background, float Radius = 0.f,
			FLinearColor Stroke = FLinearColor::Transparent, float Thickness = 0.f)
		{
			auto* Result = Widget<UBorder>(Name);
			Result->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, Radius, Stroke, Thickness));
			Result->SetBrushColor(Background);
			Result->SetPadding(FMargin(0));
			Result->SetVisibility(ESlateVisibility::HitTestInvisible);
			return Result;
		}

		UImage* Art(const TCHAR* Name, const TCHAR* TextureName = nullptr, float Alpha = 1.f, float Slice = 0.f)
		{
			auto* Result = Widget<UImage>(Name);
			Result->SetVisibility(ESlateVisibility::HitTestInvisible);
			Result->SetColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, Alpha));
			if (TextureName)
			{
				FString Asset = FString::Printf(TEXT("/Game/GameAssets/UI/Touhou/Textures/%s.%s"), TextureName, TextureName);
				auto* Texture = LoadObject<UTexture2D>(nullptr, *Asset);
				auto Brush = RogueWidgetAuthoring::ImageBrush(Texture, FVector2D(520, 520));
				if (Slice > 0)
				{
					Brush.DrawAs = ESlateBrushDrawType::Box;
					Brush.Margin = FMargin(Slice);
				}
				Result->SetBrush(Brush);
			}
			else Result->SetVisibility(ESlateVisibility::Hidden);
			return Result;
		}

		UButton* Button(const TCHAR* Name, const TCHAR* Label, const TCHAR* Caption, int Size,
			FLinearColor Background = Indigo, FLinearColor Foreground = Cream)
		{
			auto* Result = Widget<UButton>(Name);
			Result->SetVisibility(ESlateVisibility::Visible);
			Result->SetCursor(EMouseCursor::Hand);
			Result->SetIsEnabled(true);
			// Navigation is spatial on the tree; keep keyboard focus on its root when clicking.
			FindFieldChecked<FBoolProperty>(UButton::StaticClass(), TEXT("IsFocusable"))->SetPropertyValue_InContainer(Result, false);
			FButtonStyle Style;
			const bool bTile = !Label;
			const FLinearColor Transparent = FLinearColor::Transparent;
			Style.SetNormal(FSlateRoundedBoxBrush(bTile ? Transparent : FLinearColor::White, 8.f,
				bTile ? Transparent : FLinearColor(1, .77f, .5f, .45f), 1.f));
			Style.SetHovered(FSlateRoundedBoxBrush(bTile ? FLinearColor(1, .91f, .72f, .085f) : FLinearColor(1.45f, 1.45f, 1.45f), 8.f, Gold, 2.f));
			Style.SetPressed(FSlateRoundedBoxBrush(bTile ? FLinearColor(0, 0, 0, .10f) : FLinearColor(.76f,.76f,.76f), 8.f, Cream, 2.f));
			Style.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(.56f,.56f,.56f), 8.f));
			Style.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0,2,0,0));
			Result->SetStyle(Style);
			Result->SetBackgroundColor(Background);
			if (Label) Result->AddChild(Text(Label, Caption, Size, Foreground, ETextJustify::Center));
			return Result;
		}

	};

	// Use the same authored scale and landscape on the two reference pages.
	inline UCanvasPanel* MoonlitPage(FDesigner& D)
	{
		auto* Root = D.Root();
		Fill(Root, D.Box(TEXT("NightWash"), Color(TEXT("10162B"))));
		auto* Scale = D.Widget<UScaleBox>(TEXT("PageScale"));
		Scale->SetStretch(EStretch::ScaleToFit);
		Fill(Root, Scale);
		auto* Size = D.Widget<USizeBox>(TEXT("PageSize"));
		Size->SetWidthOverride(1920);
		Size->SetHeightOverride(1080);
		Scale->AddChild(Size);
		auto* Page = D.Widget<UCanvasPanel>(TEXT("PageCanvas"));
		Size->AddChild(Page);
		// Keep the shoreline in the empty lower-left lane even on ultrawide or 4:3 displays.
		auto* Scenery = LoadObject<UTexture2D>(nullptr, TEXT("/Game/GameAssets/UI/Progression/Textures/T_MoonlitPass.T_MoonlitPass"));
		if (!Scenery) return nullptr;
		auto* Backdrop = D.Art(TEXT("MoonBackdrop"));
		Backdrop->SetBrush(RogueWidgetAuthoring::ImageBrush(Scenery, FVector2D(2560, 1440)));
		Backdrop->SetVisibility(ESlateVisibility::HitTestInvisible);
		Place(Page, Backdrop, -320, -180, 2560, 1440);
		auto* Shore = LoadObject<UTexture2D>(nullptr, TEXT("/Game/GameAssets/UI/Progression/Textures/T_ToriiShore.T_ToriiShore"));
		if (!Shore) return nullptr;
		auto* Island = D.Art(TEXT("ToriiShore"));
		Island->SetBrush(RogueWidgetAuthoring::ImageBrush(Shore, FVector2D(1024, 704)));
		Island->SetVisibility(ESlateVisibility::HitTestInvisible);
		Place(Page, Island, -320, 340, 1024, 704);
		Place(Page, D.Art(TEXT("PageSeal"), TEXT("touhou_spell_seal_v2")), 65, 31, 76, 76);
		return Page;
	}
}
