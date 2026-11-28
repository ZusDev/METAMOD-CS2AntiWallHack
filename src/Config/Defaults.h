#pragma once

namespace awh
{
    inline constexpr const char* DefaultConfig = R"awhcfg(// AntiWallHack configuration. Reload the plugin after editing.

Enabled                      1       // Enable visibility filtering.
Debug                        0       // Temporary startup/map diagnostic breadcrumbs.
FilterTeammates              0       // Apply visibility filtering to teammates in team modes.
SmokeOcclusion               1       // Enable smoke checks.
AutoUpdate                   1       // Install verified GitHub releases, activated on server restart.
VisibleGraceTicks            20      // Visibility hold.
BoundsPadding                28      // Wall sample padding.
CornerPrediction             1       // Bounded, wall-clipped viewer input/velocity prediction.
CornerPredictionSeconds      0.2     // Viewer horizon, 0..0.2 seconds.
CornerMaxDistance            48      // Maximum viewer lead, 0..64 units.
)awhcfg";
}
