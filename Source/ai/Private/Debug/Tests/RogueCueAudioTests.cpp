#if WITH_DEV_AUTOMATION_TESTS
#include "Audio/RogueAudioConfig.h"
#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "Combat/Weapons/RogueWeapon_Scythe.h"
#include "Misc/AutomationTest.h"
#include "Sound/SoundWave.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRogueSoundBankAssets, "Rogue.Audio.Cues.DefaultBankAndBossCoverage",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FRogueSoundBankAssets::RunTest(const FString&)
{
    const auto* Bank=LoadObject<URogueAudioConfig>(nullptr, TEXT("/Game/Data/Audio/DA_AudioConfig.DA_AudioConfig"));
    if (!TestNotNull(TEXT("Audio asset"), Bank)) return false;
    const auto* Silver=Bank->FindWeaponAudio(ARogueWeapon_Scythe::StaticClass());
    if (TestNotNull(TEXT("Silver Blade has an explicit silent row"), Silver))
    {
        TestFalse(TEXT("Silver Blade attack audio is disabled"), Silver->bEnabled);
        TestTrue(TEXT("No Silver Blade sample is assigned"), Silver->Sounds.IsEmpty());
        FRogueAttackAudioState History;
        FRandomStream RNG(941);
        FRogueAttackAudioRequest Request;
        TestFalse(TEXT("Equipping or completing an orbit cannot select audio"),
            RogueAttackAudio::Prepare(*Silver,History,1.,RNG,Request));
    }
    auto CheckSound=[this](FName Id, USoundBase* Sound)
    {
        if (TestNotNull(*Id.ToString(), Sound))
            TestTrue(TEXT("Nonempty sound"), Sound->GetDuration()>0.f);
    };
    for (const auto Key : {TEXT("Dash"), TEXT("Coin"), TEXT("Experience"), TEXT("ShieldBreak"),
         TEXT("LevelUp"), TEXT("Revive"), TEXT("Hurt"), TEXT("BossWarning"), TEXT("AstralCrown"),
         TEXT("AstralFall"), TEXT("VoidPrison")})
        CheckSound(Key,Bank->EventSounds.FindRef(Key));
    auto* Shapes=StaticEnum<ERogueBossAttackShape>();
    for (int32 I=0; I<Shapes->NumEnums()-1; ++I)
    {
        const FName Key(*Shapes->GetNameStringByIndex(I));
        CheckSound(Key,Bank->EventSounds.FindRef(Key));
    }
    CheckSound(TEXT("Hover"),Bank->Buttons.HoverSound);
    CheckSound(TEXT("Click"),Bank->Buttons.ClickSound);
    CheckSound(TEXT("Defeat"),Bank->DefeatSound);
    CheckSound(TEXT("BossDefeat"),Bank->BossDefeatSound);
    int32 WeaponSounds=0,EnemySounds=0;
    for (const auto& Row:Bank->Weapons)
    {
        if (!Row.AttackAudio.bEnabled) continue;
        TSet<USoundBase*> Variants;
        for (const auto& Sound:Row.AttackAudio.Sounds) if(Sound) Variants.Add(Sound.Get());
        TestTrue(*Row.WeaponName,Variants.Num()>=3);
        WeaponSounds+=Variants.Num();
    }
    for (const auto& Row:Bank->Enemies)
        for (const auto& Sound:Row.AttackAudio.Sounds)
            if (Sound) ++EnemySounds;
    TestEqual(TEXT("Seven voiced player attacks"),WeaponSounds,21);
    TestEqual(TEXT("Enemy variants and default"),EnemySounds,27);
    return true;
}
#endif
