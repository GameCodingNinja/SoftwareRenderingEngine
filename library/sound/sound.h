
/************************************************************************
*    FILE NAME:       sound.h
*
*    DESCRIPTION:     Class to hold the sound data and playback state
************************************************************************/

#ifndef __sound_h__
#define __sound_h__

// Game lib dependencies
#include <sound/sounddefs.h>
#include <sound/istreamdecoder.h>

// Standard lib dependencies
#include <string>
#include <memory>
#include <cstdint>

// Forward declaration(s)
struct XMLNode;
struct SWavData;

class CSound
{
public:

    enum ESoundType
    {
        EST_NULL = 0,
        EST_LOADED,
        EST_STREAM,
    };

    CSound();
    CSound( const CSound & sound );
    ~CSound();

    // Load the sound from an XML <load> node. Context names the file and id
    // in load error messages. Plays the sound if playOnLoad is set.
    void loadFromNode( const XMLNode & node, const std::string & context );

    // Play the sound, looping until stopped if loop is true.
    // Does nothing while the sound's type, or all sound, is turned off.
    void play( bool loop = false );

    // Stop the sound
    void stop();

    // Pause the sound
    void pause();

    // Resume the sound. Does nothing while its type is turned off.
    void resume();

    // Are this sound's type and all sound switched on in CSoundMgr?
    bool isTypeEnabled() const;

    // Set/Get the volume (0.0–1.0)
    void setVolume( float volume );
    float getVolume() const;

    // Get the volume set by defaultVolume in XML (0.0–1.0)
    float getDefaultVolume() const;

    // Is the sound playing?
    bool isPlaying() const;

    // Is the sound paused?
    bool isPaused() const;

    // Free the sound data and stop playback
    void free();

    // Get the bus this sound plays on
    NDefs::EMixBus getBus() const { return m_bus; }

    // Equality/inequality operators (compare by shared data pointer)
    bool operator == ( const CSound & sound ) const;
    bool operator != ( const CSound & sound ) const;

private:

    // Sound type — loaded or stream
    ESoundType m_type;

    // Which mix bus this sound plays on, set by the XML "type" attribute
    NDefs::EMixBus m_bus;

    // Shared ownership of PCM data (copies share the same data)
    std::shared_ptr<SWavData> m_spWavData;

    // A stream's compressed file bytes, decoded as it plays (copies share
    // the same data), and the file name for error messages
    CStreamData m_spStreamData;
    std::string m_file;

    // Mixer channel this sound last played on
    SSoundHandle m_handle;

    // Normal volume of the sound (0.0–1.0)
    float m_defaultVolume;

    // Current volume of the sound (0.0–1.0)
    float m_volume;
};

#endif
