#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RogueTutorialWidgetBase.generated.h"

class ARogueHUD;
class UButton;
class UTextBlock;
class UWidgetSwitcher;

/** WBP_Tutorial owns the content. Navigation follows the actual chapter and page switchers. */
UCLASS(Abstract, Blueprintable)
class AI_API URogueTutorialWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetOwningRogueHUD(ARogueHUD* InOwningHUD);
	UFUNCTION(BlueprintCallable, Category = "Rogue|Tutorial") void SelectChapter(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "Rogue|Tutorial") void SelectPage(int32 Index);
	UFUNCTION(BlueprintPure, Category = "Rogue|Tutorial") int32 GetChapterIndex() const;
	UFUNCTION(BlueprintPure, Category = "Rogue|Tutorial") int32 GetPageIndex() const;
	UFUNCTION(BlueprintPure, Category = "Rogue|Tutorial") int32 GetPageCount() const;

protected:
	virtual void NativeConstruct() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;

private:
	UFUNCTION() void HandleCloseClicked();
	UFUNCTION() void PreviousPage();
	UFUNCTION() void NextPage();
	void StepPage(int32 Direction);
	void RefreshNavigation();
	UWidgetSwitcher* GetPages(int32 Chapter) const;
	UButton* GetSectionButton(int32 Chapter, int32 Page) const;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidgetSwitcher> ChapterSwitcher;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> PreviousPageButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> NextPageButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> PageNumberText;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Chapter0Button;
	UFUNCTION() void Chapter0Clicked() { SelectChapter(0); }
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Chapter1Button;
	UFUNCTION() void Chapter1Clicked() { SelectChapter(1); }
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Chapter2Button;
	UFUNCTION() void Chapter2Clicked() { SelectChapter(2); }
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Chapter3Button;
	UFUNCTION() void Chapter3Clicked() { SelectChapter(3); }
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Chapter4Button;
	UFUNCTION() void Chapter4Clicked() { SelectChapter(4); }
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Chapter5Button;
	UFUNCTION() void Chapter5Clicked() { SelectChapter(5); }

	UFUNCTION() void Section0Clicked() { SelectPage(0); }
	UFUNCTION() void Section1Clicked() { SelectPage(1); }
	UFUNCTION() void Section2Clicked() { SelectPage(2); }
	UFUNCTION() void Section3Clicked() { SelectPage(3); }
	UFUNCTION() void Section4Clicked() { SelectPage(4); }

	TWeakObjectPtr<ARogueHUD> OwningRogueHUD;
};
