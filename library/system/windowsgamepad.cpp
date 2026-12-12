//
//  FILE:  windowsgamepad.cpp
//  DESC:  Windows gamepads, read through XInput. XInput has four user
//         slots; a slot is checked for a newly plugged in pad once a
//         second, because asking an empty slot is slow.
//

// Physical component dependency
#include <system/gamepadmanager.h>

// Game lib dependencies
#include <utilities/genfunc.h>

// Standard lib dependencies
#include <chrono>
#include <algorithm>

// Windows dependencies
#include <windows.h>
#include <xinput.h>

namespace
{
    // How often empty slots are checked
    const std::chrono::seconds EMPTY_SLOT_CHECK(1);

    // XInput buttons in EGamepadButton order, up to the triggers
    const WORD XINPUT_BUTTON[] = {
        XINPUT_GAMEPAD_A,
        XINPUT_GAMEPAD_B,
        XINPUT_GAMEPAD_X,
        XINPUT_GAMEPAD_Y,
        XINPUT_GAMEPAD_BACK,
        0,          // Guide, which XInputGetState doesn't report
        XINPUT_GAMEPAD_START,
        XINPUT_GAMEPAD_LEFT_THUMB,
        XINPUT_GAMEPAD_RIGHT_THUMB,
        XINPUT_GAMEPAD_LEFT_SHOULDER,
        XINPUT_GAMEPAD_RIGHT_SHOULDER,
        XINPUT_GAMEPAD_DPAD_UP,
        XINPUT_GAMEPAD_DPAD_DOWN,
        XINPUT_GAMEPAD_DPAD_LEFT,
        XINPUT_GAMEPAD_DPAD_RIGHT };

    // An open XInput slot, in the same order as the manager's pads
    struct SDevice
    {
        int userIndex = 0;
    };

    // Scale a stick to -32767 to 32767. XInput sticks are already +y up.
    int Stick( SHORT value )
    {
        return std::max<int>( value, -32767 );
    }

    // Scale a trigger from 0 to 255 to 0 to 32767
    int Trigger( BYTE value )
    {
        return (value * 32767) / 255;
    }
}

struct CGamepadMgr::SPlatform
{
    std::vector<SDevice> deviceVec;
    std::chrono::steady_clock::time_point lastSlotCheck;
};


//
//  DESC: Open the gamepads plugged in now. XInput pads need no mapping file.
//
void CGamepadMgr::init( const std::string & /*mappingFile*/ )
{
    m_spPlatform = std::make_unique<SPlatform>();
    m_spPlatform->lastSlotCheck = std::chrono::steady_clock::now();

    for( int i = 0; i < XUSER_MAX_COUNT; ++i )
        openDevice( i );
}


//
//  DESC: Open a slot if a pad is plugged into it and it isn't open yet
//
void CGamepadMgr::openDevice( int userIndex )
{
    auto & deviceVec = m_spPlatform->deviceVec;
    const bool isOpen = std::any_of( deviceVec.begin(), deviceVec.end(), [userIndex]( const SDevice & device ){ return device.userIndex == userIndex; } );

    XINPUT_STATE state = {};
    if( !isOpen && (XInputGetState( userIndex, &state ) == ERROR_SUCCESS) )
    {
        SDevice device;
        device.userIndex = userIndex;
        deviceVec.push_back( device );

        const SPad & pad = addPad();

        NGenFunc::PostDebugMsg( NGenFunc::FormatString( "Gamepad added: %d - XInput user %d", pad.id, userIndex ) );
    }
}


//
//  DESC: Close a device and remove its pad
//
void CGamepadMgr::closeDevice( size_t index )
{
    m_spPlatform->deviceVec.erase( m_spPlatform->deviceVec.begin() + index );
    removePad( index );
}


//
//  DESC: Read the gamepads and push their events
//
void CGamepadMgr::poll()
{
    if( m_spPlatform != nullptr )
    {
        auto & deviceVec = m_spPlatform->deviceVec;

        const auto now = std::chrono::steady_clock::now();
        if( now - m_spPlatform->lastSlotCheck >= EMPTY_SLOT_CHECK )
        {
            m_spPlatform->lastSlotCheck = now;

            for( int i = 0; i < XUSER_MAX_COUNT; ++i )
                openDevice( i );
        }

        for( size_t i = deviceVec.size(); i-- > 0; )
        {
            XINPUT_STATE xState = {};
            if( XInputGetState( deviceVec[i].userIndex, &xState ) != ERROR_SUCCESS )
            {
                closeDevice( i );
            }
            else
            {
                const XINPUT_GAMEPAD & gamepad = xState.Gamepad;
                SState & state = m_padVec[i].rawState;

                state.buttons = 0;
                for( size_t j = 0; j < std::size(XINPUT_BUTTON); ++j )
                {
                    if( (gamepad.wButtons & XINPUT_BUTTON[j]) != 0 )
                        state.buttons |= (uint32_t)1 << j;
                }

                state.axis[GAMEPAD_AXIS_LEFTX] = Stick( gamepad.sThumbLX );
                state.axis[GAMEPAD_AXIS_LEFTY] = Stick( gamepad.sThumbLY );
                state.axis[GAMEPAD_AXIS_RIGHTX] = Stick( gamepad.sThumbRX );
                state.axis[GAMEPAD_AXIS_RIGHTY] = Stick( gamepad.sThumbRY );
                state.axis[GAMEPAD_AXIS_LEFT_TRIGGER] = Trigger( gamepad.bLeftTrigger );
                state.axis[GAMEPAD_AXIS_RIGHT_TRIGGER] = Trigger( gamepad.bRightTrigger );

                updatePad( m_padVec[i] );
            }
        }
    }
}


//
//  DESC: Close the gamepads
//
void CGamepadMgr::cleanup()
{
    m_spPlatform.reset();
    m_padVec.clear();
}


//
//  DESC: Constructor
//
CGamepadMgr::CGamepadMgr()
    : m_focus(true)
{
}


//
//  DESC: Destructor
//
CGamepadMgr::~CGamepadMgr()
{
    cleanup();
}
