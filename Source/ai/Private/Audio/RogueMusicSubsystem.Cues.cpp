#include "Audio/RogueMusicSubsystem.h"
#include "Player/RogueCharacter.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"

void URogueMusicSubsystem::PlayEventSound(FName Key, float Level, float Interval, bool bBoss)
{
    if (!CanPlayInWorld() || !LoadedConfig || SoundEffectsVolume <= KINDA_SMALL_NUMBER) return;
    USoundBase* Sound = LoadedConfig->EventSounds.FindRef(Key).Get();
    if (!Sound) return;
    UWorld* World = GetWorld();
    if (MixWorld.Get() != World) ApplyVolumes();
    const double Now = World->GetTimeSeconds();
    if (const double* Last = LastEventSeconds.Find(Key))
    {
        if (Now >= *Last && Now - *Last < Interval) return;
    }
    // A pickup chain cannot displace an incoming boss warning.
    auto& Voices = bBoss ? BossVoices : ActionVoices;
    if (!Voices)
    {
        Voices = NewObject<USoundConcurrency>(this);
        Voices->Concurrency.MaxCount = bBoss ? 5 : 6;
        Voices->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopOldest;
        Voices->Concurrency.VoiceStealReleaseTime = .025f;
    }
    auto* C = UGameplayStatics::CreateSound2D(this, Sound, Level, 1.f, 0.f, Voices, false, true);
    if (!C) return;
    C->SoundClassOverride = GetEffectsClass();
    C->bIsUISound = false;
    C->bAllowSpatialization = false;
    C->Play();
    LastEventSeconds.Add(Key, Now);
}

void URogueMusicSubsystem::ObserveLocalVitals(const ARogueCharacter& Player)
{
    if (!Player.IsLocallyControlled() || !CanPlayInWorld()) return;
    const FSoundSnapshot Now{Player.GetMoney(), Player.GetCurrentExperience(), Player.GetPlayerLevel(),
        Player.GetCurrentHealth(), Player.GetCurrentArmor(), Player.IsAlive(), Player.IsDowned()};
    const TWeakObjectPtr<const ARogueCharacter> Owner(&Player);
    FSoundSnapshot* Prev = LocalVitals.Find(Owner);
    if (!Prev)
    {
        for (auto It=LocalVitals.CreateIterator(); It; ++It)
            if (!It.Key().IsValid()) It.RemoveCurrent();
        LocalVitals.Add(Owner, Now);
        return;
    }
    // Keep the baseline fresh even while muted. A level rollover replaces the pickup chirp.
    if (Now.bAlive && Prev->bDowned) PlayEventSound(TEXT("Revive"), .56f, .65f);
    if (Prev->bAlive)
    {
        if (Prev->Armor > 0.f && Now.Armor <= 0.f) PlayEventSound(TEXT("ShieldBreak"), .55f, .34f);
        else if (Now.Health + .01f < Prev->Health) PlayEventSound(TEXT("Hurt"), .34f, .17f);
        if (Now.Level > Prev->Level) PlayEventSound(TEXT("LevelUp"), .48f, .45f);
        else if (Now.Experience > Prev->Experience) PlayEventSound(TEXT("Experience"), .21f, .14f);
        if (Now.Money > Prev->Money) PlayEventSound(TEXT("Coin"), .23f, .16f);
    }
    *Prev=Now;
}
