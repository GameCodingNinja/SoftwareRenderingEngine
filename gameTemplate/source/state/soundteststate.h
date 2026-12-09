
/************************************************************************
*    FILE NAME:       soundteststate.h
*
*    DESCRIPTION:     Temporary state with key bindings that drive the
*                     sound features under test. Removed in Phase 7 of
*                     library/sound_plan2.md.
************************************************************************/

#ifndef __sound_test_state_h__
#define __sound_test_state_h__

// Physical component dependency
#include "commonstate.h"

// Game lib dependencies
#include <sound/sounddefs.h>

// Standard lib dependencies
#include <array>
#include <string>

// Forward declaration(s)
class CSound;

class CSoundTestState : public CCommonState
{
public:

    // Constructor
    CSoundTestState();

    // Destructor
    virtual ~CSoundTestState(){};

    // Handle events
    virtual void HandleEvent( const CEvent & rEvent );

private:

    // Print the key bindings
    void printHelp() const;

    // Print what the music channel is doing
    void printStatus( const std::string & action ) const;

    // Switch the music channel to a track with a 500 ms crossfade
    void switchTrack( int index, NDefs::ESoundFadeEnd fromEndAction );

private:

    // The music tracks, by key
    std::array<CSound *, 5> m_tracks;
};

#endif
