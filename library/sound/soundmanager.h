
/************************************************************************
*    FILE NAME:       soundmanager.h
*
*    DESCRIPTION:     Sound Manager class singleton — XML-driven group
*                     loading, sound IDs, playlist IDs, bus routing
************************************************************************/

#ifndef __sound_manager_h__
#define __sound_manager_h__

// Game lib dependencies
#include <managers/managerbase.h>
#include <sound/sound.h>
#include <sound/playlist.h>

// Standard lib dependencies
#include <map>
#include <string>

class CSoundMgr : public CManagerBase
{
public:

    // Get the instance of the singleton class
    static CSoundMgr & Instance()
    {
        static CSoundMgr soundMgr;
        return soundMgr;
    }

    // Initialize the mix engine
    void init();

    // Stop, free all sounds, and shut down the mix engine
    void cleanup();

    // Load all sounds of a specific group
    void loadGroup( const std::string & group );

    // Free a sound group
    void freeGroup( const std::string & group );

    // Update timed sound behavior. Call once per frame.
    void update();

    // Play a sound (checks playlists first, then individual sounds),
    // looping until stopped if loop is true
    void play( const std::string & group, const std::string & soundID, bool loop = false );

    // Pause a sound
    void pause( const std::string & group, const std::string & soundID );

    // Resume a sound
    void resume( const std::string & group, const std::string & soundID );

    // Stop a sound
    void stop( const std::string & group, const std::string & soundID );

    // Set/Get volume for a sound (0.0–1.0)
    void setVolume( const std::string & group, const std::string & soundID, float volume );
    float getVolume( const std::string & group, const std::string & soundID );

    // Is a sound playing?
    bool isPlaying( const std::string & group, const std::string & soundID );

    // Is a sound paused?
    bool isPaused( const std::string & group, const std::string & soundID );

    // Get a sound directly (checks playlists first)
    CSound & getSound( const std::string & group, const std::string & soundID );

    // Get a playlist directly
    CPlayList & getPlayList( const std::string & group, const std::string & playLstID );

    // Stop all playing sounds
    void stopAllSound();

    // Pause all playing sounds (for pause menus)
    void pauseAll();

    // Resume all sounds paused by pauseAll
    void resumeAll();

    // Turn all sound on or off. Everything starts on. Sounds already playing
    // keep playing; new plays and resumes are blocked while off. Not saved
    // here; a game save file restores these switches.
    void setEnabled( bool enabled );
    bool isEnabled() const;

    // Turn one sound type on or off. Same rules as setEnabled().
    void setTypeEnabled( NDefs::EMixBus type, bool enabled );
    bool isTypeEnabled( NDefs::EMixBus type ) const;

    // Pause, resume, or stop every sound of one type
    void pauseType( NDefs::EMixBus type );
    void resumeType( NDefs::EMixBus type );
    void stopType( NDefs::EMixBus type );

    // Stream controls. These act on the music type.
    bool isStreamPlaying() const;
    bool isStreamPaused() const;
    void stopStream();
    void pauseStream();
    void resumeStream();

private:

    // Constructor
    CSoundMgr();

    // Destructor
    virtual ~CSoundMgr();

    // Load sounds from an XML file for a group
    void load( const std::string & group, const std::string & filePath );

private:

    // Map containing a group of sound ID's
    std::map< const std::string, std::map< const std::string, CSound > > m_soundMapMap;

    // Map containing a group of play list ID's
    std::map< const std::string, std::map< const std::string, CPlayList > > m_playListMapMap;

    // Null members for safe returns
    CPlayList m_null_playLst;
    CSound m_null_sound;

    // Flag to indicate the audio was initialized
    bool m_initialized;

    // Sound on/off switches, for all sound and per type
    bool m_enabled;
    bool m_typeEnabled[NDefs::MIX_BUS_MAX];
};

#endif
