#include "UI/Widgets/RogueTutorialWidgetBase.h"
#include "Audio/RogueMusicSubsystem.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "InputCoreTypes.h"
#include "UI/RogueHUD.h"

void URogueTutorialWidgetBase::SetOwningRogueHUD(ARogueHUD* InOwningHUD)
{
	OwningRogueHUD = InOwningHUD;
}

void URogueTutorialWidgetBase::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	URogueMusicSubsystem::BindWidgetButtonSounds(this);
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCloseClicked);
	if (PreviousPageButton) PreviousPageButton->OnClicked.AddUniqueDynamic(this, &ThisClass::PreviousPage);
	if (NextPageButton) NextPageButton->OnClicked.AddUniqueDynamic(this, &ThisClass::NextPage);
	if (Chapter0Button) Chapter0Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Chapter0Clicked);
	if (Chapter1Button) Chapter1Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Chapter1Clicked);
	if (Chapter2Button) Chapter2Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Chapter2Clicked);
	if (Chapter3Button) Chapter3Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Chapter3Clicked);
	if (Chapter4Button) Chapter4Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Chapter4Clicked);
	if (Chapter5Button) Chapter5Button->OnClicked.AddUniqueDynamic(this, &ThisClass::Chapter5Clicked);
	if (!ChapterSwitcher) return;
	for (int32 Chapter = 0; Chapter < ChapterSwitcher->GetNumWidgets(); ++Chapter)
	{
		if (auto* Tab = GetSectionButton(Chapter, 0)) Tab->OnClicked.AddUniqueDynamic(this, &ThisClass::Section0Clicked);
		if (auto* Tab = GetSectionButton(Chapter, 1)) Tab->OnClicked.AddUniqueDynamic(this, &ThisClass::Section1Clicked);
		if (auto* Tab = GetSectionButton(Chapter, 2)) Tab->OnClicked.AddUniqueDynamic(this, &ThisClass::Section2Clicked);
		if (auto* Tab = GetSectionButton(Chapter, 3)) Tab->OnClicked.AddUniqueDynamic(this, &ThisClass::Section3Clicked);
		if (auto* Tab = GetSectionButton(Chapter, 4)) Tab->OnClicked.AddUniqueDynamic(this, &ThisClass::Section4Clicked);
	}
	SelectChapter(0);
}

void URogueTutorialWidgetBase::HandleCloseClicked()
{
	if (auto* HUD = OwningRogueHUD.Get()) HUD->CloseMainMenuTutorial();
}

UWidgetSwitcher* URogueTutorialWidgetBase::GetPages(int32 Chapter) const
{
	return Cast<UWidgetSwitcher>(GetWidgetFromName(*FString::Printf(TEXT("Chapter%dPages"), Chapter)));
}

UButton* URogueTutorialWidgetBase::GetSectionButton(int32 Chapter, int32 Page) const
{
	return Cast<UButton>(GetWidgetFromName(*FString::Printf(TEXT("Chapter%dSection%d"), Chapter, Page)));
}

int32 URogueTutorialWidgetBase::GetChapterIndex() const
{
	return ChapterSwitcher ? ChapterSwitcher->GetActiveWidgetIndex() : INDEX_NONE;
}

int32 URogueTutorialWidgetBase::GetPageIndex() const
{
	const auto* Pages = GetPages(GetChapterIndex());
	return Pages ? Pages->GetActiveWidgetIndex() : 0;
}

int32 URogueTutorialWidgetBase::GetPageCount() const
{
	const auto* Pages = GetPages(GetChapterIndex());
	return Pages ? Pages->GetNumWidgets() : 1;
}

void URogueTutorialWidgetBase::SelectChapter(int32 Index)
{
	if (!ChapterSwitcher || Index < 0 || Index >= ChapterSwitcher->GetNumWidgets()) return;
	ChapterSwitcher->SetActiveWidgetIndex(Index);
	// Older hand-authored chapters may still contain a scroll box.
	if (auto* Scroll = Cast<UScrollBox>(ChapterSwitcher->GetActiveWidget())) Scroll->ScrollToStart();
	RefreshNavigation();
}

void URogueTutorialWidgetBase::SelectPage(int32 Index)
{
	auto* Pages = GetPages(GetChapterIndex());
	if (!Pages || Index < 0 || Index >= Pages->GetNumWidgets()) return;
	Pages->SetActiveWidgetIndex(Index);
	RefreshNavigation();
}

void URogueTutorialWidgetBase::PreviousPage() { StepPage(-1); }
void URogueTutorialWidgetBase::NextPage() { StepPage(1); }

void URogueTutorialWidgetBase::StepPage(int32 Direction)
{
	if (!ChapterSwitcher) return;
	const int32 Next = GetPageIndex() + Direction;
	if (Next >= 0 && Next < GetPageCount())
	{
		SelectPage(Next);
		return;
	}
	// Sequential reading always enters at the near end. Direct chapter jumps keep the last page.
	const int32 Chapter = GetChapterIndex() + Direction;
	if (Chapter < 0 || Chapter >= ChapterSwitcher->GetNumWidgets()) return;
	ChapterSwitcher->SetActiveWidgetIndex(Chapter);
	if (auto* Pages = GetPages(Chapter)) Pages->SetActiveWidgetIndex(Direction > 0 ? 0 : Pages->GetNumWidgets() - 1);
	RefreshNavigation();
}

void URogueTutorialWidgetBase::RefreshNavigation()
{
	if (!ChapterSwitcher) return;
	const int32 Current = GetChapterIndex();
	UButton* Buttons[] = {Chapter0Button, Chapter1Button, Chapter2Button, Chapter3Button, Chapter4Button, Chapter5Button};
	const FLinearColor Red = FColor::FromHex(TEXT("A53444"));
	for (int32 I = 0; I < UE_ARRAY_COUNT(Buttons); ++I)
	{
		if (Buttons[I]) Buttons[I]->SetBackgroundColor(I == Current ? Red : FLinearColor(FColor::FromHex(TEXT("293049"))));
	}
	int32 Total = 0, Position = 0;
	for (int32 I = 0; I < ChapterSwitcher->GetNumWidgets(); ++I)
	{
		if (I == Current) Position = Total + GetPageIndex() + 1;
		const auto* Pages = GetPages(I);
		Total += Pages ? Pages->GetNumWidgets() : 1;
	}
	for (int32 I = 0; I < GetPageCount(); ++I)
	{
		if (auto* Tab = GetSectionButton(Current, I))
		{
			const bool bActive = GetPageIndex() == I;
			Tab->SetBackgroundColor(bActive ? Red : FLinearColor(FColor::FromHex(TEXT("E3D6C6"))));
			if (auto* Text = Cast<UTextBlock>(Tab->GetChildAt(0)))
				Text->SetColorAndOpacity(FLinearColor(FColor::FromHex(bActive ? TEXT("FFF6E6") : TEXT("443449"))));
		}
	}
	if (PreviousPageButton) PreviousPageButton->SetIsEnabled(Position > 1);
	if (NextPageButton) NextPageButton->SetIsEnabled(Position < Total);
	if (PageNumberText) PageNumberText->SetText(FText::FromString(FString::Printf(TEXT("%02d  /  %02d"), Position, Total)));
}

FReply URogueTutorialWidgetBase::NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (FMath::IsNearlyZero(Event.GetWheelDelta())) return Super::NativeOnMouseWheel(Geometry, Event);
	StepPage(Event.GetWheelDelta() > 0.f ? -1 : 1);
	return FReply::Handled();
}

FReply URogueTutorialWidgetBase::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right) HandleCloseClicked();
	else if (Key == EKeys::Left || Key == EKeys::Q || Key == EKeys::PageUp || Key == EKeys::Gamepad_DPad_Left) PreviousPage();
	else if (Key == EKeys::Right || Key == EKeys::E || Key == EKeys::PageDown || Key == EKeys::Gamepad_DPad_Right) NextPage();
	else if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up) SelectChapter(GetChapterIndex() - 1);
	else if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down) SelectChapter(GetChapterIndex() + 1);
	else
	{
		const FKey Shortcuts[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six};
		for (int32 I = 0; I < UE_ARRAY_COUNT(Shortcuts); ++I)
			if (Key == Shortcuts[I]) { SelectChapter(I); return FReply::Handled(); }
		return Super::NativeOnPreviewKeyDown(Geometry, Event);
	}
	return FReply::Handled();
}
