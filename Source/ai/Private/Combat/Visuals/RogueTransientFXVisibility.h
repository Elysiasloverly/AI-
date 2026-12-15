#pragma once

#include "ConvexVolume.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace RogueTransientFXVisibility
{
    // Only for tiny, stationary, cosmetic bursts. Moving projectiles, cast cues,
    // persistent fields and telegraphs must remain available when the view turns.
    inline bool CanSkipHit(const UWorld& World, const FVector& Center, float Radius, float Lifetime)
    {
        if (!(Lifetime > 0.f && Lifetime <= .25f && Radius > 0.f && Radius <= 600.f))
        {
            return false;
        }

        const UGameInstance* Instance = World.GetGameInstance();
        const auto& Views = World.CachedViewInfoRenderedLastFrame;
        if (!Instance || !Instance->GetNumLocalPlayers() || Views.Num() < Instance->GetNumLocalPlayers()
            || World.GetTimeSeconds() - World.LastRenderTime > .1)
        {
            return false;
        }

        // Allow for camera motion during the flash, including a full-speed dash
        // (4200 cm/s by default), plus a frame of lag and camera shake.
        const float PaddedRadius = Radius + 180.f + 4200.f * Lifetime;
        for (const FWorldCachedViewInfo& View : Views)
        {
            FConvexVolume Frustum;
            GetViewFrustumBounds(Frustum, View.ViewProjectionMatrix, true);
            if (Frustum.Planes.Num() < 4 || Frustum.IntersectSphere(Center, PaddedRadius))
            {
                return false;
            }
        }
        return true;
    }
}
