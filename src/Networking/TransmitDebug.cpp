#include "Plugin.h"

void AntiWallHack::DebugTransmit( CCheckTransmitInfo** infos, int count, const char* stage, std::chrono::steady_clock::time_point started ) noexcept
{
    if ( !settings.Debug )
    {
        return;
    }

    auto& diagnostics = joinDiagnostics;
    const double elapsed = std::chrono::duration<double, std::milli>( std::chrono::steady_clock::now() - started ).count();
    ++diagnostics.callbacks;
    diagnostics.totalMilliseconds += elapsed;
    diagnostics.maxMilliseconds = std::max( diagnostics.maxMilliseconds, elapsed );
    diagnostics.lastStage = stage;

    if ( !infos || count < 1 || count > PlayerLimit )
    {
        ++diagnostics.invalidBatches;
        return;
    }

    diagnostics.maxRecipients = std::max( diagnostics.maxRecipients, count );
    diagnostics.maxRays = std::max( diagnostics.maxRays, traces );

    if ( traces >= TraceBudget && diagnostics.budgetTick != frameTick )
    {
        diagnostics.budgetTick = frameTick;
        ++diagnostics.budgetTicks;
    }

    for ( int index = 0; index < count; ++index )
    {
        const auto* info = reinterpret_cast<const TransmitInfo*>( infos[index] );

        if ( !info )
        {
            ++diagnostics.nullInfos;
            continue;
        }

        const int slot = info->slot.Get();

        if ( slot < 0 || slot >= PlayerLimit )
        {
            ++diagnostics.invalidSlots;
            continue;
        }

        auto& recipient = diagnostics.slots[slot];

        if ( info->fullUpdate )
        {
            ++recipient.fullUpdates;
        }
        else
        {
            ++recipient.normalUpdates;
        }

        if ( !info->entities || !info->deletion || info->entities == info->deletion )
        {
            ++diagnostics.invalidMasks;
        }
    }
}

void AntiWallHack::DebugConnections() noexcept
{
    if ( !settings.Debug )
    {
        return;
    }

    try
    {
        const auto now = std::chrono::steady_clock::now();

        if ( now < joinDiagnostics.nextPoll )
        {
            return;
        }

        joinDiagnostics.nextPoll = now + std::chrono::seconds( 1 );
        auto* server = network ? network->GetIGameServer() : nullptr;
        auto* globals = server ? server->GetGlobals() : nullptr;

        if ( !globals || !resources || !traceManager )
        {
            return;
        }

        auto* system = Field<CGameEntitySystem*>( resources, entitySystemOffset );

        if ( !system )
        {
            return;
        }

        const bool report = now >= joinDiagnostics.nextReport;
        int controllers = 0, channels = 0, bots = 0;
        char message[640];

        for ( int slot = 0; slot < PlayerLimit; ++slot )
        {
            auto& previous = joinDiagnostics.slots[slot];
            auto* controller = EntityAt( system, CEntityIndex( slot + 1 ) );
            const bool valid = controller && IsClass( controller, "CCSPlayerController" );
            const uint32 handle = valid ? controller->GetRefEHandle().ToInt() : 0;
            const int connected = valid ? Field<int>( controller, offsets.connected ) : -1;
            const int team = valid ? Field<uint8>( controller, offsets.team ) : 0;
            const bool bot = valid && ( Field<uint32>( controller, offsets.flags ) & FL_FAKECLIENT ) != 0;
            const bool channel = engineServer && slot < server->GetMaxClients() && engineServer->GetPlayerNetInfo( CPlayerSlot( slot ) );
            const int signon = channel ? static_cast<int>( engineServer->GetClientSignonState( CPlayerSlot( slot ) ) ) : -1;
            controllers += valid;
            channels += channel;
            bots += bot;

            const bool changed = handle != previous.controller || connected != previous.connected || team != previous.team || bot != previous.bot || channel != previous.channel || signon != previous.signon;

            if ( changed || ( report && ( valid || channel || previous.fullUpdates || previous.normalUpdates || previous.withheld ) ) )
            {
                std::snprintf( message, sizeof( message ), "Join tick=%d slot=%d controller=%u connected=%d signon=%d team=%d bot=%d channel=%d full_updates=%llu normal_updates=%llu withheld=%llu", globals->tickcount, slot, handle, connected, signon, team, int( bot ), int( channel ), static_cast<unsigned long long>( previous.fullUpdates ), static_cast<unsigned long long>( previous.normalUpdates ), static_cast<unsigned long long>( previous.withheld ) );
                DebugStage( message );
            }

            previous.controller = handle;
            previous.connected = connected;
            previous.signon = signon;
            previous.team = team;
            previous.bot = bot;
            previous.channel = channel;

            if ( report )
            {
                previous.fullUpdates = previous.normalUpdates = previous.withheld = 0;
            }
        }

        if ( report )
        {
            auto& diagnostics = joinDiagnostics;
            std::snprintf( message, sizeof( message ), "Join summary tick=%d max_clients=%d controllers=%d network_channels=%d bots=%d callbacks=%llu max_recipients=%d stage=%s invalid_batches=%llu invalid_slots=%llu invalid_masks=%llu null_infos=%llu max_rays=%d budget_ticks=%llu callback_total_ms=%.3f callback_max_ms=%.3f VIS=%d filter_teammates=%d smoke_ready=%d", globals->tickcount, server->GetMaxClients(), controllers, channels, bots, static_cast<unsigned long long>( diagnostics.callbacks ), diagnostics.maxRecipients, diagnostics.lastStage, static_cast<unsigned long long>( diagnostics.invalidBatches ), static_cast<unsigned long long>( diagnostics.invalidSlots ), static_cast<unsigned long long>( diagnostics.invalidMasks ), static_cast<unsigned long long>( diagnostics.nullInfos ), diagnostics.maxRays, static_cast<unsigned long long>( diagnostics.budgetTicks ), diagnostics.totalMilliseconds, diagnostics.maxMilliseconds, int( visibility.Ready() ), int( filterSameTeam ), int( smokeAvailable ) );
            DebugStage( message );
            diagnostics.callbacks = diagnostics.invalidBatches = diagnostics.invalidSlots = diagnostics.invalidMasks = diagnostics.nullInfos = diagnostics.budgetTicks = 0;
            diagnostics.maxRecipients = diagnostics.maxRays = 0;
            diagnostics.totalMilliseconds = diagnostics.maxMilliseconds = 0;
            diagnostics.nextReport = now + std::chrono::seconds( 10 );
        }
    }
    catch ( ... )
    {
    }
}
