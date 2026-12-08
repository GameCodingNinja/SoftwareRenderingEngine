
/************************************************************************
*    FILE NAME:       sound.cpp
*
*    DESCRIPTION:     Class to hold the sound data and playback state
************************************************************************/

// Physical component dependency
#include <sound/sound.h>

// Game lib dependencies
#include <sound/mixengine.h>
#include <sound/codecfactory.h>
#include <sound/wavcodec.h>
#include <utilities/exceptionhandling.h>
#include <utilities/genfunc.h>
#include <utilities/xmlParser.h>
#include <utilities/xmlparsehelper.h>
#include <sound/soundmanager.h>

// Standard lib dependencies
#include <cstring>
#include <algorithm>


/************************************************************************
*    DESC:  Constructor
************************************************************************/
CSound::CSound() :
    m_type( EST_NULL ),
    m_bus( NDefs::EFFECT ),
    m_defaultVolume( 1.0f ),
    m_volume( 1.0f )
{
}


/************************************************************************
*    DESC:  Copy Constructor — shares the PCM data via shared_ptr
************************************************************************/
CSound::CSound( const CSound & sound ) :
    m_type( sound.m_type ),
    m_bus( sound.m_bus ),
    m_spWavData( sound.m_spWavData ),
    m_spStreamData( sound.m_spStreamData ),
    m_file( sound.m_file ),
    m_handle( sound.m_handle ),
    m_defaultVolume( sound.m_defaultVolume ),
    m_volume( sound.m_volume )
{
}


/************************************************************************
*    DESC:  Destructor
************************************************************************/
CSound::~CSound()
{
    // Don't free the sound here because copies share the data.
    // free() is called explicitly by CSoundMgr::freeGroup().
}


/************************************************************************
*    DESC:  Free the sound data and stop playback
************************************************************************/
void CSound::free()
{
    stop();
    m_spWavData.reset();
    m_spStreamData.reset();
}


/************************************************************************
*    DESC:  Load the sound from an XML <load> node
************************************************************************/
void CSound::loadFromNode( const XMLNode & node, const std::string & context )
{
    NParseHelper::checkAttributes( node,
        { "id", "file", "stream", "defaultVolume", "initVolume", "type", "playOnLoad", "loop" },
        context );

    if( !node.isAttributeSet( "file" ) )
        throw NExcept::CCriticalException( "Sound Load Error!",
            NGenFunc::FormatString( "Sound is missing the file attribute (%s).\n\n%s\nLine: %d",
                context, __FUNCTION__, __LINE__ ) );

    // Type selects the mix bus. Defaults to effect.
    m_bus = NDefs::EFFECT;
    if( node.isAttributeSet( "type" ) )
    {
        const char * type = node.getAttribute( "type" );

        if( std::strcmp( type, "music" ) == 0 )
            m_bus = NDefs::MUSIC;
        else if( std::strcmp( type, "ambient" ) == 0 )
            m_bus = NDefs::AMBIENT;
        else if( std::strcmp( type, "dialog" ) == 0 )
            m_bus = NDefs::DIALOG;
        else if( std::strcmp( type, "effect" ) == 0 )
            m_bus = NDefs::EFFECT;
        else
            throw NExcept::CCriticalException( "Sound Load Error!",
                NGenFunc::FormatString( "Unknown sound type \"%s\"; use music, ambient, dialog, or effect (%s).\n\n%s\nLine: %d",
                    type, context, __FUNCTION__, __LINE__ ) );
    }

    m_type = NParseHelper::loadBool( node, "stream", false, context ) ? EST_STREAM : EST_LOADED;

    m_defaultVolume = NParseHelper::loadFloat( node, "defaultVolume", 1.0f, 0.0f, 1.0f, context );
    m_volume = NParseHelper::loadFloat( node, "initVolume", m_defaultVolume, 0.0f, 1.0f, context );

    const bool playOnLoad = NParseHelper::loadBool( node, "playOnLoad", false, context );
    const bool loop = NParseHelper::loadBool( node, "loop", false, context );

    m_file = node.getAttribute( "file" );

    if( m_type == EST_STREAM )
    {
        // Keep the compressed bytes; each play() decodes them a little at
        // a time. Open a decoder now so a bad file fails at load time.
        m_spStreamData = NCodecFactory::loadStreamData( m_file );
        const uint16_t channels = NCodecFactory::openStream( m_spStreamData, m_file )->getChannels();

        if( (channels == 0) || (channels > 2) )
            throw NExcept::CCriticalException( "Sound Load Error!",
                NGenFunc::FormatString( "Streamed sounds must be mono or stereo; %s has %d channels (%s).\n\n%s\nLine: %d",
                    m_file.c_str(), channels, context, __FUNCTION__, __LINE__ ) );
    }
    else
    {
        // Load via the codec factory (auto-detects WAV, OGG, MP3, FLAC)
        m_spWavData = std::make_shared<SWavData>( NCodecFactory::load( m_file ) );

        // Resample to match the device sample rate if they differ
        NAudioResample::resample( *m_spWavData, CMixEngine::Instance().getSpec().sampleRate );
    }

    if( playOnLoad )
        play( loop );
}


/************************************************************************
*    DESC:  Play the sound
************************************************************************/
void CSound::play( bool loop )
{
    if( (m_spWavData || m_spStreamData) && isTypeEnabled() )
    {
        if( m_spStreamData )
            m_handle = CMixEngine::Instance().playStream( NCodecFactory::openStream( m_spStreamData, m_file ), m_bus, loop, m_volume );
        else
            m_handle = CMixEngine::Instance().playSound( *m_spWavData, m_bus, loop, m_volume );

        if( m_handle.channel < 0 )
        {
            NGenFunc::PostDebugMsg( NGenFunc::FormatString(
                "Sound play error: no channel available.\n\n%s\nLine: %d",
                __FUNCTION__, __LINE__ ) );
        }
    }
}


/************************************************************************
*    DESC:  Stop the sound
************************************************************************/
void CSound::stop()
{
    CMixEngine::Instance().stopChannel( m_handle );
    m_handle = SSoundHandle();
}


/************************************************************************
*    DESC:  Pause the sound
************************************************************************/
void CSound::pause()
{
    CMixEngine::Instance().pauseChannel( m_handle );
}


/************************************************************************
*    DESC:  Resume the sound
************************************************************************/
void CSound::resume()
{
    if( isTypeEnabled() )
        CMixEngine::Instance().resumeChannel( m_handle );
}


/************************************************************************
*    DESC:  Is this sound's type enabled? Checks the all-sound switch and
*           the switch for this sound's type.
************************************************************************/
bool CSound::isTypeEnabled() const
{
    const CSoundMgr & soundMgr = CSoundMgr::Instance();
    return soundMgr.isEnabled() && soundMgr.isTypeEnabled( m_bus );
}


/************************************************************************
*    DESC:  Set/Get the volume (0.0–1.0)
************************************************************************/
void CSound::setVolume( float volume )
{
    m_volume = std::clamp( volume, 0.0f, 1.0f );

    // Update the live channel volume if playing
    CMixEngine::Instance().setChannelVolume( m_handle, m_volume );
}

float CSound::getVolume() const
{
    return m_volume;
}


/************************************************************************
*    DESC:  Get the volume set by defaultVolume in XML (0.0–1.0)
************************************************************************/
float CSound::getDefaultVolume() const
{
    return m_defaultVolume;
}


/************************************************************************
*    DESC:  Is the sound playing?
************************************************************************/
bool CSound::isPlaying() const
{
    return CMixEngine::Instance().isChannelPlaying( m_handle );
}


/************************************************************************
*    DESC:  Is the sound paused?
************************************************************************/
bool CSound::isPaused() const
{
    return CMixEngine::Instance().isChannelPaused( m_handle );
}


/************************************************************************
*    DESC:  Equality operator — compare by shared data pointer
************************************************************************/
bool CSound::operator == ( const CSound & sound ) const
{
    return ( (m_spWavData == sound.m_spWavData) && (m_spStreamData == sound.m_spStreamData) );
}

bool CSound::operator != ( const CSound & sound ) const
{
    return !( *this == sound );
}
