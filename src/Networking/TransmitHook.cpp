#include "Plugin.h"

KHook::Return<void> AntiWallHack::OnTransmit( ISource2GameEntities*, CCheckTransmitInfo** infos, int count, CBitVec<16384>&, CBitVec<16384>&, const Entity2Networkable_t**,
                                              const uint16*, int )
{
    const auto debugStarted = settings.Debug ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};

    if ( !debugTransmitSeen )
    {
        debugTransmitSeen = true;
        DebugStage( "OnTransmit: first callback" );
    }

    if ( faulted || !settings.Enabled || !infos || count < 1 || count > 64 )
    {
        DebugTransmit( infos, count, faulted ? "faulted" : !settings.Enabled ? "disabled" : "invalid batch", debugStarted );
        return { KHook::Action::Ignore };
    }

    try
    {
        auto* server = network->GetIGameServer();
        auto* globals = server ? server->GetGlobals() : nullptr;
        // CheckTransmit can run during loading before the world/trace manager
        // is ready. Do not query map/addon state until the original readiness
        // prerequisites hold.
        if ( !server || !globals || !traceManager )
        {
            DebugTransmit( infos, count, "waiting for engine readiness", debugStarted );
            Reset();
            return { KHook::Action::Ignore };
        }

        bool tracing = settings.Debug && !debugTransmitReady;

        if ( tracing )
        {
            DebugStage( "OnTransmit: readiness guard passed, GetAddonName" );
        }

        const char* addonName = server->GetAddonName();
        const std::string addon = addonName ? addonName : "";

        if ( tracing )
        {
            DebugStage( "OnTransmit: GetAddonName returned, GetMapName" );
        }

        const char* activeMap = server->GetMapName();

        if ( tracing )
        {
            DebugStage( "OnTransmit: GetMapName returned, resolving VIS identity" );
        }

        const std::string map = activeMap ? activeMap : "";
        auto identity = visibility.Ready() ? RuntimeMapIdentity( visMapName, map, addon ) : MapIdentity( map, addon );

        if ( settings.Debug && ( tracing || ( !identity.empty() && visMapName != identity ) ) )
        {
            const auto message = "VIS identity: current=" + visMapName + ", map=" + map + ", addon=" + addon + ", resolved=" + identity;
            DebugStage( message.c_str() );
        }

        if ( identity.empty() )
        {
            DebugTransmit( infos, count, "waiting for valid map identity", debugStarted );
            Reset();
            return { KHook::Action::Ignore };
        }
        else if ( visMapName != identity )
        {
            LoadVisibility( identity.c_str() );
        }
        else
        {
            UpdateVisibility();
        }

        if ( tracing )
        {
            debugTransmitReady = true;
            DebugStage( "OnTransmit: VIS update returned" );
        }

        NotifyMissingVisibility();

        if ( !visibility.Ready() )
        {
            DebugTransmit( infos, count, "waiting for VIS", debugStarted );
            Reset();
            return { KHook::Action::Ignore };
        }

        entitySystem = Field<CGameEntitySystem*>( resources, entitySystemOffset );
        ConfigureConvar();
        ConVarRefAbstract cvar( "sv_enable_donttransmit" );

        if ( !globals || !entitySystem || !traceManager || ( cvar.IsValidRef() && cvar.GetBool() ) || !RoundActive() )
        {
            DebugTransmit( infos, count, "round or filtering prerequisites inactive", debugStarted );
            Reset();
            return { KHook::Action::Ignore };
        }

        if ( !debugFrameSeen )
        {
            DebugStage( "OnTransmit: capturing first player frame" );
        }

        BeginFrame( globals->tickcount, globals->curtime );

        if ( !debugFrameSeen )
        {
            debugFrameSeen = true;
            DebugStage( "OnTransmit: first player frame captured" );
        }

        // Establish all shared holds in this batch before touching any masks.
        for ( int i = 0; i < count; ++i )
        {
            int index = RotatedIndex( i, uint32_t( globals->tickcount ), count );
            auto* info = reinterpret_cast<TransmitInfo*>( infos[index] );

            if ( !info || info->fullUpdate || !info->entities || !info->deletion || info->entities == info->deletion )
            {
                continue;
            }

            const int slot = info->slot.Get();

            if ( slot >= 0 && slot < PlayerLimit )
            {
                EvaluateViewer( slot, globals->tickcount );
            }
        }

        for ( int i = 0; i < count; ++i )
        {
            int index = RotatedIndex( i, uint32_t( globals->tickcount ), count );
            auto* info = reinterpret_cast<TransmitInfo*>( infos[index] );

            if ( !info || info->fullUpdate || !info->entities || !info->deletion || info->entities == info->deletion )
            {
                continue;
            }

            int slot = info->slot.Get();

            if ( slot < 0 || slot >= 64 )
            {
                continue;
            }

            for ( auto h : GetHidden( slot, globals->tickcount ) )
            {
                if ( EntityAt( entitySystem, h ) )
                {
                    const bool withheld = Withhold( info->entities->Base(), info->deletion->Base(), h.GetEntryIndex() );

                    if ( settings.Debug && withheld )
                    {
                        ++joinDiagnostics.slots[slot].withheld;
                    }
                }
            }
        }

        DebugTransmit( infos, count, "filtered", debugStarted );
    }
    catch ( const std::exception& ex )
    {
        DebugTransmit( infos, count, "exception", debugStarted );
        faulted = true;
        Reset();
        META_CONPRINTF( "[AntiWallHack] Filtering disabled after error: %s\n", ex.what() );
    }

    return { KHook::Action::Ignore };
}
