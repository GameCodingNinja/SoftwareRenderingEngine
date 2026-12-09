
/************************************************************************
*    FILE NAME:       soundteststate.cpp
*
*    DESCRIPTION:     Temporary state with key bindings that drive the
*                     sound features under test. Removed in Phase 7 of
*                     library/sound_plan2.md.
************************************************************************/

// Physical component dependency
#include "soundteststate.h"

// Game lib dependencies
#include <sound/soundmanager.h>
#include <utilities/genfunc.h>

namespace
{
    const char * MUSIC_CHANNEL = "music";
    const char * LEVEL_GROUP = "(level_1)";
    const char * TRACK_IDS[] = { "LOOP_Synthetic_Humanity", "LOOP_Techno_in_Space_0", "LOOP_Techno_in_Space_1",
                                 "LOOP_Techno_in_Space_2", "LOOP_City-Showdown" };
}


/************************************************************************
*    DESC:  Constructor
************************************************************************/
CSoundTestState::CSoundTestState()
{
    m_gameState = EGS_SOUND_TEST;
    m_nextState = EGS_SOUND_TEST;

    CSoundMgr & soundMgr = CSoundMgr::Instance();

    // The boss music playlists and the inOrder sample. They use sounds from
    // (music) and (menu), which are already loaded.
    soundMgr.loadGroup( LEVEL_GROUP );

    for( size_t i = 0; i < m_tracks.size(); ++i )
        m_tracks[i] = &soundMgr.getSound( "(music)", TRACK_IDS[i] );

    // The title music started itself through playOnLoad
    soundMgr.setChannelSound( MUSIC_CHANNEL, m_tracks[0] );

    printHelp();
    printStatus( "Sound test started" );
}


/************************************************************************
*    DESC:  Handle events
************************************************************************/
void CSoundTestState::HandleEvent( const CEvent & rEvent )
{
    CCommonState::HandleEvent( rEvent );

    if( (rEvent.type == EVENT_KEY_DOWN) && !rEvent.key.repeat )
    {
        CSoundMgr & soundMgr = CSoundMgr::Instance();
        CSound * pChannelSound = soundMgr.getChannelSound( MUSIC_CHANNEL );

        switch( rEvent.key.keyCode )
        {
            case KEY_1: switchTrack( 0, NDefs::ESND_FADE_STOP ); break;
            case KEY_2: switchTrack( 1, NDefs::ESND_FADE_STOP ); break;
            case KEY_3: switchTrack( 2, NDefs::ESND_FADE_STOP ); break;
            case KEY_4: switchTrack( 3, NDefs::ESND_FADE_STOP ); break;
            case KEY_5: switchTrack( 4, NDefs::ESND_FADE_STOP ); break;

            case KEY_Q: switchTrack( 0, NDefs::ESND_FADE_PAUSE ); break;
            case KEY_W: switchTrack( 1, NDefs::ESND_FADE_PAUSE ); break;
            case KEY_E: switchTrack( 2, NDefs::ESND_FADE_PAUSE ); break;
            case KEY_R: switchTrack( 3, NDefs::ESND_FADE_PAUSE ); break;
            case KEY_T: switchTrack( 4, NDefs::ESND_FADE_PAUSE ); break;

            case KEY_P:
                if( pChannelSound != nullptr )
                    pChannelSound->fadeTo( 0.0f, 1000, NDefs::ESND_FADE_PAUSE );
                printStatus( "Fade out over 1 s, then pause" );
                break;

            case KEY_O:
                if( pChannelSound != nullptr )
                    soundMgr.playOnChannel( MUSIC_CHANNEL, *pChannelSound, 1000 );
                printStatus( "Resume (or play) and fade in over 1 s" );
                break;

            case KEY_S:
                if( pChannelSound != nullptr )
                    pChannelSound->fadeTo( 0.0f, 1000, NDefs::ESND_FADE_STOP );
                printStatus( "Fade out over 1 s, then stop" );
                break;

            case KEY_L:
                if( pChannelSound != nullptr )
                    pChannelSound->fadeTo( 0.05f, 2000 );
                printStatus( "Fade to 0.05 over 2 s and keep playing" );
                break;

            case KEY_SPACE:
                soundMgr.play( "(menu)", "select" );
                printStatus( "Menu select sound" );
                break;

            case KEY_B:
                soundMgr.play( LEVEL_GROUP, "boss_battle_start" );
                printStatus( "Boss battle start: alarm, music channel swaps to the boss track" );
                break;

            case KEY_N:
                soundMgr.play( LEVEL_GROUP, "boss_battle_end" );
                printStatus( "Boss battle end: the track before the boss resumes and fades in" );
                break;

            case KEY_M:
                soundMgr.play( LEVEL_GROUP, "script_test" );
                printStatus( "inOrder script sample" );
                break;

            case KEY_Z:
                soundMgr.pauseLoopingSounds( LEVEL_GROUP );
                printStatus( "Pause looping sounds of (level_1); its scripts freeze" );
                break;

            case KEY_X:
                soundMgr.resumeLoopingSounds( LEVEL_GROUP );
                printStatus( "Resume looping sounds of (level_1); its scripts continue" );
                break;

            case KEY_C:
                soundMgr.stopGroup( LEVEL_GROUP );
                printStatus( "Stop (level_1): its scripts and the sounds they hold" );
                break;

            case KEY_I: printStatus( "Status" ); break;
            case KEY_H: printHelp(); break;

            default: break;
        }
    }
}


/************************************************************************
*    DESC:  Switch the music channel to a track with a 500 ms crossfade
************************************************************************/
void CSoundTestState::switchTrack( int index, NDefs::ESoundFadeEnd fromEndAction )
{
    CSoundMgr::Instance().playOnChannel( MUSIC_CHANNEL, *m_tracks[index], 500, fromEndAction );

    printStatus( NGenFunc::FormatString( "Crossfade to track %d; the old track will %s", index + 1,
        (fromEndAction == NDefs::ESND_FADE_PAUSE) ? "pause" : "stop" ) );
}


/************************************************************************
*    DESC:  Print the key bindings
************************************************************************/
void CSoundTestState::printHelp() const
{
    NGenFunc::PostDebugMsg(
        "Sound test keys:\n"
        "  1-5    crossfade the music channel to track 1-5 (500 ms); the old track stops\n"
        "  Q-T    same tracks, but the old track pauses so it resumes where it left off\n"
        "  P      fade the channel's track out over 1 s, then pause\n"
        "  O      resume (or play) the channel's track and fade it in over 1 s\n"
        "  S      fade the channel's track out over 1 s, then stop\n"
        "  L      fade the channel's track to 0.05 over 2 s\n"
        "  Space  play the menu select playlist\n"
        "  B      boss battle start script (alarm stops at about 7 s)\n"
        "  N      boss battle end script (the earlier track resumes and fades in)\n"
        "  M      inOrder script sample (menu sounds)\n"
        "  Z / X  pause / resume looping sounds of (level_1); its scripts freeze / continue\n"
        "  C      stop (level_1): its scripts and the sounds they hold\n"
        "  I      print the status    H  print this help" );
}


/************************************************************************
*    DESC:  Print what the music channel is doing. Volumes are read now,
*           so a fade that just started still shows its start.
************************************************************************/
void CSoundTestState::printStatus( const std::string & action ) const
{
    std::string status = action + "\n";

    const CSound * pChannelSound = CSoundMgr::Instance().getChannelSound( MUSIC_CHANNEL );

    for( size_t i = 0; i < m_tracks.size(); ++i )
    {
        const CSound & track = *m_tracks[i];
        const char * state = track.isPlaying() ? "playing" : (track.isPaused() ? "paused" : "stopped");

        status += NGenFunc::FormatString( "  %c %d %-26s %-8s volume %.2f\n",
            (pChannelSound == &track) ? '>' : ' ', static_cast<int>( i + 1 ), TRACK_IDS[i], state, track.getVolume() );
    }

    CSoundMgr & soundMgr = CSoundMgr::Instance();
    const CSound & alarm = soundMgr.getSound( LEVEL_GROUP, "boss_alarm" );
    status += NGenFunc::FormatString( "    alarm %-24s %-8s volume %.2f\n", "",
        alarm.isPlaying() ? "playing" : (alarm.isPaused() ? "paused" : "stopped"), alarm.getVolume() );

    for( const char * id : { "boss_battle_start", "boss_battle_end", "script_test" } )
    {
        status += NGenFunc::FormatString( "    script %-23s %s\n", id,
            soundMgr.isPlaying( LEVEL_GROUP, id ) ? "running" : (soundMgr.isPaused( LEVEL_GROUP, id ) ? "frozen" : "done") );
    }

    NGenFunc::PostDebugMsg( status );
}
