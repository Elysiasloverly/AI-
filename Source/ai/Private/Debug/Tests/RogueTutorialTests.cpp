#if WITH_DEV_AUTOMATION_TESTS
#include "UI/Widgets/RogueTutorialWidgetBase.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Enemies/Data/RogueBossSkillTypes.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Misc/AutomationTest.h"

namespace RogueTutorialTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	URogueTutorialWidgetBase* CreateGuide()
	{
		UClass* Class = LoadClass<URogueTutorialWidgetBase>(nullptr, TEXT("/Game/UMG/Menus/MainMenu/WBP_Tutorial.WBP_Tutorial_C"));
		if (!Class) return nullptr;
		auto* Guide = NewObject<URogueTutorialWidgetBase>(GetTransientPackage(), Class);
		return Guide->Initialize() ? Guide : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRogueTutorialNavigationTest, "Rogue.UI.Tutorial.ChaptersAndPageBoundaries", RogueTutorialTests::Flags)
bool FRogueTutorialNavigationTest::RunTest(const FString&)
{
	auto* Guide = RogueTutorialTests::CreateGuide();
	if (!TestNotNull(TEXT("Tutorial blueprint initializes"), Guide)) return false;
	auto* Chapters = Cast<UWidgetSwitcher>(Guide->GetWidgetFromName(TEXT("ChapterSwitcher")));
	auto* Back = Cast<UButton>(Guide->GetWidgetFromName(TEXT("PreviousPageButton")));
	auto* Forward = Cast<UButton>(Guide->GetWidgetFromName(TEXT("NextPageButton")));
	// Call the button handlers without constructing Slate or requiring a player world.
	auto* Next = Guide->FindFunction(TEXT("NextPage"));
	auto* Previous = Guide->FindFunction(TEXT("PreviousPage"));
	if (!TestNotNull(TEXT("Chapter switcher"), Chapters) || !TestNotNull(TEXT("Previous button"), Back)
		|| !TestNotNull(TEXT("Next button"), Forward) || !TestNotNull(TEXT("Next callback"), Next)
		|| !TestNotNull(TEXT("Previous callback"), Previous)) return false;

	constexpr int32 Counts[] = {1, 1, 2, 1, 5, 1};
	constexpr int32 ChapterCount = UE_ARRAY_COUNT(Counts);
	TestEqual(TEXT("Six chapters"), Chapters->GetNumWidgets(), ChapterCount);
	Guide->SelectChapter(0);
	Guide->SelectPage(0);
	Guide->ProcessEvent(Previous, nullptr);
	TestEqual(TEXT("Cannot wrap before the first chapter"), Guide->GetChapterIndex(), 0);
	TestFalse(TEXT("Back is disabled at the start"), Back->GetIsEnabled());
	for (int32 Chapter = 0; Chapter < ChapterCount; ++Chapter)
	{
		const FString Prefix = FString::Printf(TEXT("Chapter%d"), Chapter);
		TestNotNull(*Prefix, Cast<UButton>(Guide->GetWidgetFromName(*(Prefix + TEXT("Button")))));
		TestEqual(*(Prefix + TEXT(" page count")), Guide->GetPageCount(), Counts[Chapter]);
		for (int32 Page = 0; Page < Counts[Chapter]; ++Page)
		{
			TestEqual(TEXT("Forward enters each chapter in order"), Guide->GetChapterIndex(), Chapter);
			TestEqual(TEXT("Forward visits every page"), Guide->GetPageIndex(), Page);
			if (Counts[Chapter] > 1)
			{
				const FString Tab = Prefix + FString::Printf(TEXT("Section%d"), Page);
				TestNotNull(*Tab, Cast<UButton>(Guide->GetWidgetFromName(*Tab)));
			}
			Guide->ProcessEvent(Next, nullptr);
		}
	}
	TestEqual(TEXT("Cannot wrap after the last chapter"), Guide->GetChapterIndex(), ChapterCount - 1);
	TestFalse(TEXT("Next is disabled at the end"), Forward->GetIsEnabled());
	Guide->ProcessEvent(Previous, nullptr);
	TestEqual(TEXT("Back enters the previous chapter"), Guide->GetChapterIndex(), 4);
	TestEqual(TEXT("Back enters its last page"), Guide->GetPageIndex(), 4);
	TestTrue(TEXT("Forward is enabled again"), Forward->GetIsEnabled());

	Guide->SelectPage(2);
	Guide->SelectChapter(2);
	TestEqual(TEXT("Weapon chapter remembers the last page read"), Guide->GetPageIndex(), 1);
	Guide->SelectChapter(4);
	TestEqual(TEXT("Bestiary remembers its own page"), Guide->GetPageIndex(), 2);
	Guide->SelectPage(-1);
	Guide->SelectPage(Counts[4]);
	Guide->SelectChapter(-1);
	Guide->SelectChapter(ChapterCount);
	TestEqual(TEXT("Invalid chapter jumps are ignored"), Guide->GetChapterIndex(), 4);
	TestEqual(TEXT("Invalid page jumps are ignored"), Guide->GetPageIndex(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRogueTutorialBossEntriesTest, "Rogue.UI.Tutorial.BossEntriesMatchSkillTable", RogueTutorialTests::Flags)
bool FRogueTutorialBossEntriesTest::RunTest(const FString&)
{
	auto* Guide = RogueTutorialTests::CreateGuide();
	const auto* Skills = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/Enemies/DT_BossSkills.DT_BossSkills"));
	if (!TestNotNull(TEXT("Tutorial blueprint initializes"), Guide) || !TestNotNull(TEXT("Boss skill catalog"), Skills)) return false;
	const TArray<FName> Rows = Skills->GetRowNames();
	TestEqual(TEXT("Boss skills covered by this guide"), Rows.Num(), 14);
	for (FName Name : Rows)
	{
		const auto* Row = Skills->FindRow<FRogueBossSkillRow>(Name, TEXT("Tutorial boss entries"));
		const FString Key = Name.ToString();
		const auto* Icon = Cast<UImage>(Guide->GetWidgetFromName(*(TEXT("BossGuideIcon") + Key)));
		const auto* Title = Cast<UTextBlock>(Guide->GetWidgetFromName(*(TEXT("BossGuideTitle") + Key)));
		const auto* Body = Cast<UTextBlock>(Guide->GetWidgetFromName(*(TEXT("BossGuideText") + Key)));
		if (!TestNotNull(*Key, Row) || !TestNotNull(*(Key + TEXT(" icon")), Icon)
			|| !TestNotNull(*(Key + TEXT(" heading")), Title) || !TestNotNull(*(Key + TEXT(" description")), Body)) continue;
		TestTrue(*(Key + TEXT(" shows the skill's actual icon")), Row->Icon && Icon->GetBrush().GetResourceObject() == Row->Icon.Get());
		TestEqual(*(Key + TEXT(" uses the skill name")), Title->GetText().ToString(), Row->DisplayName.ToString());
		TestFalse(*(Key + TEXT(" includes a gameplay explanation")), Body->GetText().IsEmptyOrWhitespace());
		TestTrue(*(Key + TEXT(" icon and text share the same page")), Icon->GetParent() && Icon->GetParent() == Title->GetParent()
			&& Title->GetParent() == Body->GetParent());
	}
	return true;
}
#endif
