//
//  FILE:  linuxgamepad.cpp
//  DESC:  Linux gamepads, read from their evdev nodes in /dev/input.
//         inotify finds pads plugged in later. As in SDL, a node's keys,
//         axes, and digital hats are numbered like an SDL joystick, and a
//         binding list turns them into gamepad buttons and axes. The list
//         comes from SDL's gamecontrollerdb when the pad's GUID is in it,
//         otherwise from SDL's guessed Linux gamepad mapping
//         (LINUX_JoystickGetGamepadMapping).
//

// Physical component dependency
#include <system/gamepadmanager.h>

// Game lib dependencies
#include <utilities/genfunc.h>

// Standard lib dependencies
#include <string>
#include <string_view>
#include <algorithm>
#include <filesystem>
#include <climits>
#include <cstring>
#include <cctype>

// Linux dependencies
#include <linux/input.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>

namespace
{
    const char * INPUT_DIR = "/dev/input";

    const int USB_VENDOR_SONY = 0x054c;

    // SDL joystick axis range
    const int AXIS_MIN = -32768;
    const int AXIS_MAX = 32767;

    // Hats, as pairs of absolute axes from ABS_HAT0X
    const int HAT_COUNT = 4;

    // Bit arrays filled by EVIOCGBIT and EVIOCGKEY
    const size_t BITS_PER_LONG = sizeof(unsigned long) * CHAR_BIT;
    constexpr size_t NBits( size_t count ) { return (count + BITS_PER_LONG - 1) / BITS_PER_LONG; }

    bool TestBit( const unsigned long * pBits, int bit )
    {
        return ((pBits[bit / BITS_PER_LONG] >> (bit % BITS_PER_LONG)) & 1) != 0;
    }

    // Is this file name an event node, such as "event9"
    bool IsEventNode( const std::string & name )
    {
        return name.starts_with( "event" );
    }

    // An SDL joystick GUID
    using TGuid = std::array<uint8_t, 16>;

    // A Linux line of the mapping database
    struct SDbEntry
    {
        TGuid guid = {};
        int crc = -1;           // -1 when the line has no crc field
        std::string name;
        std::string bindings;   // The fields after the name
    };

    // What a binding reads
    enum EInput : uint8_t
    {
        INPUT_BUTTON,
        INPUT_AXIS,
        INPUT_HAT
    };

    // A binding from a joystick button, axis, or hat to a gamepad button or axis.
    // Axis ranges follow SDL: a half axis binding acts only inside its half.
    struct SBind
    {
        EInput input = INPUT_BUTTON;
        int index = 0;
        int hatMask = 0;
        int inMin = AXIS_MIN;
        int inMax = AXIS_MAX;

        bool toAxis = false;
        EGamepadAxis axis = GAMEPAD_AXIS_MAX;
        EGamepadButton button = GAMEPAD_BUTTON_MAX;
        int outMin = AXIS_MIN;
        int outMax = AXIS_MAX;
    };

    // An open gamepad node, in the same order as the manager's pads
    struct SDevice
    {
        int fd = -1;
        std::string path;

        // Joystick numbering of the node's keys, axes, and hats. -1 if unused.
        std::vector<int16_t> keyButton = std::vector<int16_t>( KEY_CNT, -1 );
        std::array<int8_t, ABS_CNT> absAxis;
        std::array<int8_t, HAT_COUNT> hatIndex;
        std::array<int, ABS_CNT> absMin = {};
        std::array<int, ABS_CNT> absMax = {};

        // Joystick state
        std::vector<bool> buttonDown;
        std::vector<int> axisValue;
        std::vector<std::array<int, 2>> hatValue;

        std::vector<SBind> bindVec;

        SDevice()
        {
            absAxis.fill( -1 );
            hatIndex.fill( -1 );
        }
    };

    // Gamepad button and axis names in the mapping database
    struct STargetName
    {
        const char * pName;
        bool axis;
        int target;
    };

    const STargetName TARGET_NAME[] = {
        { "a", false, GAMEPAD_BUTTON_A },
        { "b", false, GAMEPAD_BUTTON_B },
        { "x", false, GAMEPAD_BUTTON_X },
        { "y", false, GAMEPAD_BUTTON_Y },
        { "back", false, GAMEPAD_BUTTON_BACK },
        { "guide", false, GAMEPAD_BUTTON_GUIDE },
        { "start", false, GAMEPAD_BUTTON_START },
        { "leftstick", false, GAMEPAD_BUTTON_LEFT_STICK },
        { "rightstick", false, GAMEPAD_BUTTON_RIGHT_STICK },
        { "leftshoulder", false, GAMEPAD_BUTTON_LEFT_SHOULDER },
        { "rightshoulder", false, GAMEPAD_BUTTON_RIGHT_SHOULDER },
        { "dpup", false, GAMEPAD_BUTTON_DPAD_UP },
        { "dpdown", false, GAMEPAD_BUTTON_DPAD_DOWN },
        { "dpleft", false, GAMEPAD_BUTTON_DPAD_LEFT },
        { "dpright", false, GAMEPAD_BUTTON_DPAD_RIGHT },
        { "leftx", true, GAMEPAD_AXIS_LEFTX },
        { "lefty", true, GAMEPAD_AXIS_LEFTY },
        { "rightx", true, GAMEPAD_AXIS_RIGHTX },
        { "righty", true, GAMEPAD_AXIS_RIGHTY },
        { "lefttrigger", true, GAMEPAD_AXIS_LEFT_TRIGGER },
        { "righttrigger", true, GAMEPAD_AXIS_RIGHT_TRIGGER } };

    // Hat masks, as in SDL
    const int HAT_UP = 1;
    const int HAT_RIGHT = 2;
    const int HAT_DOWN = 4;
    const int HAT_LEFT = 8;
}

struct CGamepadMgr::SPlatform
{
    int inotifyFd = -1;
    std::vector<SDevice> deviceVec;
    std::vector<SDbEntry> dbVec;
};

namespace
{
    //
    //  DESC: SDL's CRC16 (SDL_crc16), used for the name in a GUID
    //
    uint16_t Crc16( const std::string & str )
    {
        uint16_t crc = 0;

        for( unsigned char c : str )
        {
            uint8_t r = (uint8_t)crc ^ c;
            uint16_t byteCrc = 0;
            for( int i = 0; i < 8; ++i )
            {
                byteCrc = (((byteCrc ^ r) & 1) ? 0xA001 : 0) ^ (byteCrc >> 1);
                r >>= 1;
            }

            crc = byteCrc ^ (crc >> 8);
        }

        return crc;
    }


    //
    //  DESC: Build a node's GUID as SDL_CreateJoystickGUID() does, with the
    //        name CRC left out, as SDL does when it matches mappings
    //
    TGuid MakeGuid( const input_id & inputId, const std::string & name )
    {
        TGuid guid = {};
        auto put16 = [&guid]( int index, uint16_t value )
            { guid[index] = value & 0xff; guid[index + 1] = value >> 8; };

        put16( 0, inputId.bustype );

        if( inputId.vendor != 0 )
        {
            put16( 4, inputId.vendor );
            put16( 8, inputId.product );
            put16( 12, inputId.version );
        }
        else
        {
            std::memcpy( &guid[4], name.c_str(), std::min<size_t>( name.size(), guid.size() - 5 ) );
        }

        return guid;
    }


    //
    //  DESC: Read a GUID from 32 hex digits. Returns false if it isn't one.
    //
    bool ParseGuid( std::string_view str, TGuid & guid )
    {
        bool valid = (str.size() == guid.size() * 2);

        for( size_t i = 0; valid && (i < str.size()); ++i )
        {
            const char c = str[i];
            const int digit = std::isdigit( (unsigned char)c ) ? (c - '0') :
                              ((c >= 'a') && (c <= 'f')) ? (c - 'a' + 10) :
                              ((c >= 'A') && (c <= 'F')) ? (c - 'A' + 10) : -1;

            valid = (digit >= 0);
            guid[i / 2] = (i % 2 == 0) ? (digit << 4) : (guid[i / 2] | digit);
        }

        return valid;
    }


    //
    //  DESC: Load the Linux lines of the mapping database. Lines for other
    //        platforms and lines that don't parse are skipped, as in SDL.
    //
    std::vector<SDbEntry> LoadMappingDb( const std::string & filePath )
    {
        std::vector<SDbEntry> dbVec;

        size_t size = 0;
        const std::shared_ptr<char[]> spBuf = NGenFunc::FileToBuf( filePath, size );
        std::string_view text( spBuf.get() );

        while( !text.empty() )
        {
            const size_t lineEnd = std::min( text.find_first_of( "\r\n" ), text.size() );
            const std::string_view line = text.substr( 0, lineEnd );
            text.remove_prefix( std::min( lineEnd + 1, text.size() ) );

            const size_t guidEnd = line.find( ',' );
            const size_t nameEnd = (guidEnd == std::string_view::npos) ? guidEnd : line.find( ',', guidEnd + 1 );

            SDbEntry entry;
            if( !line.starts_with( '#' ) && (nameEnd != std::string_view::npos) && ParseGuid( line.substr( 0, guidEnd ), entry.guid ) )
            {
                entry.name = line.substr( guidEnd + 1, nameEnd - guidEnd - 1 );
                entry.bindings = line.substr( nameEnd + 1 );

                const size_t crc = entry.bindings.find( "crc:" );
                if( crc != std::string::npos )
                    entry.crc = (int)std::strtol( entry.bindings.c_str() + crc + 4, nullptr, 16 );

                // A line with no platform is for every platform
                std::string_view platform;
                const size_t platformStart = entry.bindings.find( "platform:" );
                if( platformStart != std::string::npos )
                {
                    platform = std::string_view( entry.bindings ).substr( platformStart + 9 );
                    platform = platform.substr( 0, platform.find( ',' ) );
                }

                if( platform.empty() || (platform == "Linux") )
                    dbVec.push_back( entry );
            }
        }

        return dbVec;
    }


    //
    //  DESC: Find a node's database line, as SDL does: a later line wins, a
    //        line with a crc field must match the name's CRC, and if no
    //        line matches the version, one that ignores it is used.
    //
    const SDbEntry * FindMapping( const std::vector<SDbEntry> & dbVec, const input_id & inputId, const std::string & name )
    {
        const SDbEntry * pEntry = nullptr;
        const TGuid guid = MakeGuid( inputId, name );
        const int crc = Crc16( name );
        const int passes = ((inputId.vendor != 0) && (inputId.product != 0)) ? 2 : 1;

        for( int pass = 0; (pass < passes) && (pEntry == nullptr); ++pass )
        {
            for( size_t i = dbVec.size(); (i-- > 0) && (pEntry == nullptr); )
            {
                TGuid entryGuid = dbVec[i].guid;
                TGuid deviceGuid = guid;

                // The second pass ignores the version
                if( pass == 1 )
                {
                    entryGuid[12] = entryGuid[13] = 0;
                    deviceGuid[12] = deviceGuid[13] = 0;
                }

                if( (entryGuid == deviceGuid) && ((dbVec[i].crc < 0) || (dbVec[i].crc == crc)) )
                    pEntry = &dbVec[i];
            }
        }

        return pEntry;
    }


    //
    //  DESC: Set a binding's gamepad target from its name, with an optional
    //        + or - for half of an axis. Returns false for names this
    //        engine doesn't use, such as misc1 or paddle1.
    //
    bool ParseTarget( std::string_view name, SBind & bind )
    {
        char half = 0;
        if( name.starts_with( '+' ) || name.starts_with( '-' ) )
        {
            half = name[0];
            name.remove_prefix( 1 );
        }

        const STargetName * pTarget = nullptr;
        for( const auto & target : TARGET_NAME )
        {
            if( name == target.pName )
                pTarget = &target;
        }

        if( pTarget != nullptr )
        {
            bind.toAxis = pTarget->axis;

            if( pTarget->axis )
            {
                bind.axis = EGamepadAxis(pTarget->target);
                bind.outMin = 0;
                bind.outMax = AXIS_MAX;

                if( (bind.axis != GAMEPAD_AXIS_LEFT_TRIGGER) && (bind.axis != GAMEPAD_AXIS_RIGHT_TRIGGER) )
                {
                    if( half == '-' )
                        bind.outMax = AXIS_MIN;
                    else if( half != '+' )
                        bind.outMin = AXIS_MIN;
                }
            }
            else
            {
                bind.button = EGamepadButton(pTarget->target);
            }
        }

        return (pTarget != nullptr);
    }


    //
    //  DESC: Set a binding's joystick input: bN, hN.M, or aN with an
    //        optional + or - for half the axis and ~ to invert it.
    //        Returns false if it isn't one or the node doesn't have it.
    //
    bool ParseInput( std::string_view str, const SDevice & device, SBind & bind )
    {
        char half = 0;
        if( str.starts_with( '+' ) || str.starts_with( '-' ) )
        {
            half = str[0];
            str.remove_prefix( 1 );
        }

        const bool invert = str.ends_with( '~' );
        if( invert )
            str.remove_suffix( 1 );

        bool valid = (str.size() >= 2) && std::isdigit( (unsigned char)str[1] );
        if( valid )
        {
            bind.index = std::atoi( std::string( str.substr( 1 ) ).c_str() );

            if( str[0] == 'b' )
            {
                bind.input = INPUT_BUTTON;
                valid = ((size_t)bind.index < device.buttonDown.size());
            }
            else if( str[0] == 'a' )
            {
                bind.input = INPUT_AXIS;
                bind.inMin = (half == 0) ? AXIS_MIN : 0;
                bind.inMax = (half == '-') ? AXIS_MIN : AXIS_MAX;
                if( invert )
                    std::swap( bind.inMin, bind.inMax );

                valid = ((size_t)bind.index < device.axisValue.size());
            }
            else if( (str[0] == 'h') && (str.find( '.' ) != std::string_view::npos) )
            {
                bind.input = INPUT_HAT;
                bind.hatMask = std::atoi( std::string( str.substr( str.find( '.' ) + 1 ) ).c_str() );
                valid = ((size_t)bind.index < device.hatValue.size());
            }
            else
            {
                valid = false;
            }
        }

        return valid;
    }


    //
    //  DESC: Add the bindings of a mapping string, such as "a:b0,leftx:a0".
    //        Fields this engine doesn't use, such as platform, are skipped.
    //
    void AddBindings( SDevice & device, std::string_view bindings )
    {
        while( !bindings.empty() )
        {
            const size_t fieldEnd = std::min( bindings.find( ',' ), bindings.size() );
            const std::string_view field = bindings.substr( 0, fieldEnd );
            bindings.remove_prefix( std::min( fieldEnd + 1, bindings.size() ) );

            const size_t colon = field.find( ':' );
            SBind bind;
            if( (colon != std::string_view::npos) &&
                ParseTarget( field.substr( 0, colon ), bind ) &&
                ParseInput( field.substr( colon + 1 ), device, bind ) )
            {
                device.bindVec.push_back( bind );
            }
        }
    }


    //
    //  DESC: Build SDL's guessed mapping for a node that follows the Linux
    //        gamepad spec. Triggers can be ABS_HAT2Y/X (the spec),
    //        ABS_BRAKE/GAS (Android), or ABS_Z/RZ (older Xbox and
    //        PlayStation pads); pads without ABS_RX/RY use ABS_Z/RZ for the
    //        right stick. Xbox pads use BTN_X and BTN_Y; Sony pads use
    //        BTN_WEST and BTN_NORTH, which have the same codes the other way round.
    //
    std::string GuessBindings( const SDevice & device, bool sony )
    {
        std::string bindings;
        auto key = [&]( const char * pTarget, int code )
        {
            bool found = (device.keyButton[code] >= 0);
            if( found )
                bindings += NGenFunc::FormatString( "%s:b%d,", pTarget, device.keyButton[code] );
            return found;
        };
        auto abs = [&]( const char * pTarget, int code, const char * pHalf = "" )
        {
            bool found = (device.absAxis[code] >= 0);
            if( found )
                bindings += NGenFunc::FormatString( "%s:%sa%d,", pTarget, pHalf, device.absAxis[code] );
            return found;
        };

        key( "a", BTN_A );
        key( "b", BTN_B );
        key( "x", sony ? BTN_WEST : BTN_X );
        key( "y", sony ? BTN_NORTH : BTN_Y );
        key( "back", BTN_SELECT );
        key( "start", BTN_START );
        key( "guide", BTN_MODE );
        key( "leftstick", BTN_THUMBL );
        key( "rightstick", BTN_THUMBR );
        key( "leftshoulder", BTN_TL );
        key( "rightshoulder", BTN_TR );

        // Prefer the dpad buttons, then a digital hat, then hat axes
        if( !key( "dpup", BTN_DPAD_UP ) )
        {
            if( device.hatIndex[0] >= 0 )
                bindings += NGenFunc::FormatString( "dpup:h%d.1,dpright:h%d.2,dpdown:h%d.4,dpleft:h%d.8,",
                    device.hatIndex[0], device.hatIndex[0], device.hatIndex[0], device.hatIndex[0] );
            else
            {
                abs( "dpup", ABS_HAT0Y, "-" );
                abs( "dpdown", ABS_HAT0Y, "+" );
                abs( "dpleft", ABS_HAT0X, "-" );
                abs( "dpright", ABS_HAT0X, "+" );
            }
        }
        else
        {
            key( "dpdown", BTN_DPAD_DOWN );
            key( "dpleft", BTN_DPAD_LEFT );
            key( "dpright", BTN_DPAD_RIGHT );
        }

        const bool rightStickZ = (device.absAxis[ABS_RX] < 0) && (device.absAxis[ABS_Z] >= 0) && (device.absAxis[ABS_RZ] >= 0);

        abs( "leftx", ABS_X );
        abs( "lefty", ABS_Y );
        abs( "rightx", rightStickZ ? ABS_Z : ABS_RX );
        abs( "righty", rightStickZ ? ABS_RZ : ABS_RY );

        if( !abs( "lefttrigger", ABS_HAT2Y ) && !abs( "lefttrigger", ABS_BRAKE ) &&
            (rightStickZ || !abs( "lefttrigger", ABS_Z )) )
            key( "lefttrigger", BTN_TL2 );

        if( !abs( "righttrigger", ABS_HAT2X ) && !abs( "righttrigger", ABS_GAS ) &&
            (rightStickZ || !abs( "righttrigger", ABS_RZ )) )
            key( "righttrigger", BTN_TR2 );

        return bindings;
    }


    //
    //  DESC: Number the node's keys, axes, and digital hats as SDL does
    //        (ConfigJoystick): keys from BTN_JOYSTICK up, then the ones
    //        below it; hats whose axes run -1 to 1 or have no fuzz, flat,
    //        or resolution; then the other absolute axes.
    //
    void NumberInputs( SDevice & device, const unsigned long * pKeyBits, const unsigned long * pAbsBits )
    {
        int buttonCount = 0;
        for( int code = BTN_JOYSTICK; code < KEY_MAX; ++code )
        {
            if( TestBit( pKeyBits, code ) )
                device.keyButton[code] = buttonCount++;
        }

        for( int code = 0; code < BTN_JOYSTICK; ++code )
        {
            if( TestBit( pKeyBits, code ) )
                device.keyButton[code] = buttonCount++;
        }

        std::array<input_absinfo, ABS_CNT> absInfo = {};
        std::array<bool, ABS_CNT> hasAbs = {};
        for( int code = 0; code < ABS_MAX; ++code )
        {
            hasAbs[code] = TestBit( pAbsBits, code ) && (ioctl( device.fd, EVIOCGABS(code), &absInfo[code] ) >= 0);
            device.absMin[code] = absInfo[code].minimum;
            device.absMax[code] = absInfo[code].maximum;
        }

        int hatCount = 0;
        for( int hat = 0; hat < HAT_COUNT; ++hat )
        {
            const int x = ABS_HAT0X + (hat * 2);
            bool any = false;
            bool unitRange = true;
            bool noFilter = true;

            for( int code = x; code <= x + 1; ++code )
            {
                if( hasAbs[code] )
                {
                    any = true;
                    unitRange = unitRange && (absInfo[code].minimum == -1) && (absInfo[code].maximum == 1);
                    noFilter = noFilter && (absInfo[code].fuzz == 0) && (absInfo[code].flat == 0) && (absInfo[code].resolution == 0);
                }
            }

            if( any && (unitRange || noFilter) )
                device.hatIndex[hat] = hatCount++;
        }

        int axisCount = 0;
        for( int code = 0; code < ABS_MAX; ++code )
        {
            const bool digitalHat = (code >= ABS_HAT0X) && (code <= ABS_HAT3Y) && (device.hatIndex[(code - ABS_HAT0X) / 2] >= 0);

            if( hasAbs[code] && !digitalHat )
                device.absAxis[code] = axisCount++;
        }

        device.buttonDown.assign( buttonCount, false );
        device.axisValue.assign( axisCount, 0 );
        device.hatValue.assign( hatCount, { 0, 0 } );
    }


    //
    //  DESC: Set the joystick state from an evdev key or absolute axis
    //
    void SetKey( SDevice & device, int code, bool down )
    {
        if( (code >= 0) && (code < KEY_CNT) && (device.keyButton[code] >= 0) )
            device.buttonDown[device.keyButton[code]] = down;
    }

    void SetAbs( SDevice & device, int code, int value )
    {
        if( (code >= 0) && (code < ABS_CNT) )
        {
            const int min = device.absMin[code];
            const int max = device.absMax[code];
            const int hat = (code - ABS_HAT0X) / 2;

            if( (code >= ABS_HAT0X) && (code <= ABS_HAT3Y) && (device.hatIndex[hat] >= 0) )
            {
                const int center = (min + max) / 2;
                device.hatValue[device.hatIndex[hat]][(code - ABS_HAT0X) % 2] = (value < center) ? -1 : ((value > center) ? 1 : 0);
            }
            else if( device.absAxis[code] >= 0 )
            {
                const int64_t range = std::max( max - min, 1 );
                device.axisValue[device.absAxis[code]] =
                    (int)std::clamp<int64_t>( ((int64_t)value - min) * (AXIS_MAX - AXIS_MIN) / range + AXIS_MIN, AXIS_MIN, AXIS_MAX );
            }
        }
    }


    //
    //  DESC: Turn the joystick state into gamepad buttons and axes through
    //        the bindings. When several bindings drive one axis, the
    //        furthest from center wins. Gamepad y axes are +y down in the
    //        mapping, as in SDL, and +y up in this engine.
    //
    void BuildState( const SDevice & device, CGamepadMgr::SState & state )
    {
        state = CGamepadMgr::SState();

        for( const auto & bind : device.bindVec )
        {
            bool active = false;
            float position = 1.f;

            if( bind.input == INPUT_BUTTON )
            {
                active = device.buttonDown[bind.index];
            }
            else if( bind.input == INPUT_HAT )
            {
                const auto & hat = device.hatValue[bind.index];
                const int mask = ((hat[1] < 0) ? HAT_UP : 0) | ((hat[0] > 0) ? HAT_RIGHT : 0) |
                                 ((hat[1] > 0) ? HAT_DOWN : 0) | ((hat[0] < 0) ? HAT_LEFT : 0);
                active = ((mask & bind.hatMask) != 0);
            }
            else
            {
                const int value = device.axisValue[bind.index];
                active = (value >= std::min( bind.inMin, bind.inMax )) && (value <= std::max( bind.inMin, bind.inMax ));
                position = (float)(value - bind.inMin) / (float)(bind.inMax - bind.inMin);
            }

            if( active && bind.toAxis )
            {
                const int value = bind.outMin + (int)(position * (bind.outMax - bind.outMin));
                if( std::abs( value ) > std::abs( state.axis[bind.axis] ) )
                    state.axis[bind.axis] = value;
            }
            else if( active && (position >= 0.5f) )
            {
                state.buttons |= (uint32_t)1 << bind.button;
            }
        }

        for( int axis = 0; axis < GAMEPAD_AXIS_LEFT_TRIGGER; ++axis )
        {
            state.axis[axis] = std::clamp( state.axis[axis], -AXIS_MAX, AXIS_MAX );
            if( (axis == GAMEPAD_AXIS_LEFTY) || (axis == GAMEPAD_AXIS_RIGHTY) )
                state.axis[axis] = -state.axis[axis];
        }
    }
}


//
//  DESC: Constructor
//
CGamepadMgr::CGamepadMgr()
    : m_focus(true)
{
}


//
//  DESC: Load the mapping database, open the gamepads plugged in now, and
//        start watching for more
//
void CGamepadMgr::init( const std::string & mappingFile )
{
    m_spPlatform = std::make_unique<SPlatform>();
    m_spPlatform->dbVec = LoadMappingDb( mappingFile );

    // Without inotify, pads plugged in later aren't found
    m_spPlatform->inotifyFd = inotify_init1( IN_NONBLOCK | IN_CLOEXEC );
    if( (m_spPlatform->inotifyFd >= 0) &&
        (inotify_add_watch( m_spPlatform->inotifyFd, INPUT_DIR, IN_CREATE | IN_ATTRIB | IN_MOVED_TO | IN_DELETE | IN_MOVED_FROM ) < 0) )
    {
        close( m_spPlatform->inotifyFd );
        m_spPlatform->inotifyFd = -1;
    }

    if( m_spPlatform->inotifyFd < 0 )
        NGenFunc::PostDebugMsg( "Gamepads plugged in later won't be found (no inotify)" );

    // Open in node order so IDs stay the same between runs
    std::vector<std::string> pathVec;
    std::error_code error;
    for( const auto & entry : std::filesystem::directory_iterator( INPUT_DIR, error ) )
    {
        if( IsEventNode( entry.path().filename().string() ) )
            pathVec.push_back( entry.path().string() );
    }

    std::sort( pathVec.begin(), pathVec.end(), []( const std::string & a, const std::string & b )
        { return (a.size() != b.size()) ? (a.size() < b.size()) : (a < b); } );

    for( const auto & path : pathVec )
        openDevice( path );
}


//
//  DESC: Open an event node if it's a gamepad that isn't open yet: one in
//        the mapping database, or one that follows the Linux gamepad spec.
//        Nodes that can't be opened, such as ones udev hasn't given
//        permissions to yet, are tried again on their next inotify
//        attribute change.
//
void CGamepadMgr::openDevice( const std::string & path )
{
    auto & deviceVec = m_spPlatform->deviceVec;
    const bool isOpen = std::any_of( deviceVec.begin(), deviceVec.end(), [&path]( const SDevice & device ){ return device.path == path; } );

    const int fd = isOpen ? -1 : open( path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC );
    if( fd >= 0 )
    {
        unsigned long keyBits[NBits(KEY_CNT)] = {};
        unsigned long absBits[NBits(ABS_CNT)] = {};
        input_id inputId = {};
        char name[128] = {};

        ioctl( fd, EVIOCGBIT(EV_KEY, sizeof(keyBits)), keyBits );
        ioctl( fd, EVIOCGBIT(EV_ABS, sizeof(absBits)), absBits );
        ioctl( fd, EVIOCGID, &inputId );
        ioctl( fd, EVIOCGNAME(sizeof(name) - 1), name );

        // Pads such as the DualShock 4 add motion sensor and touchpad nodes
        // with the pad's IDs. Skip them as SDL does (SDL_EVDEV_GuessDeviceClass).
        unsigned long propBits[NBits(INPUT_PROP_CNT)] = {};
        ioctl( fd, EVIOCGPROP(sizeof(propBits)), propBits );

        const bool notPad =
            TestBit( propBits, INPUT_PROP_ACCELEROMETER ) || TestBit( propBits, INPUT_PROP_POINTING_STICK ) ||
            TestBit( propBits, INPUT_PROP_BUTTONPAD ) || TestBit( propBits, INPUT_PROP_TOPBUTTONPAD ) ||
            TestBit( propBits, INPUT_PROP_SEMI_MT ) || TestBit( keyBits, BTN_TOOL_FINGER ) ||
            TestBit( keyBits, BTN_TOUCH ) || TestBit( keyBits, BTN_MOUSE ) ||
            std::all_of( std::begin(keyBits), std::end(keyBits), []( unsigned long bits ){ return bits == 0; } );

        const SDbEntry * pEntry = notPad ? nullptr : FindMapping( m_spPlatform->dbVec, inputId, name );

        if( notPad || ((pEntry == nullptr) && !TestBit( keyBits, BTN_GAMEPAD )) )
        {
            close( fd );
        }
        else
        {
            SDevice device;
            device.fd = fd;
            device.path = path;
            NumberInputs( device, keyBits, absBits );

            if( pEntry != nullptr )
                AddBindings( device, pEntry->bindings );
            else
                AddBindings( device, GuessBindings( device, inputId.vendor == USB_VENDOR_SONY ) );

            // Start from the pad's current state
            unsigned long keyState[NBits(KEY_CNT)] = {};
            ioctl( fd, EVIOCGKEY(sizeof(keyState)), keyState );
            for( int code = 0; code < KEY_CNT; ++code )
                SetKey( device, code, TestBit( keyState, code ) );

            for( int code = 0; code < ABS_CNT; ++code )
            {
                input_absinfo absInfo = {};
                if( TestBit( absBits, code ) && (ioctl( fd, EVIOCGABS(code), &absInfo ) >= 0) )
                    SetAbs( device, code, absInfo.value );
            }

            SPad & pad = addPad();
            BuildState( device, pad.rawState );
            updatePad( pad );

            NGenFunc::PostDebugMsg( NGenFunc::FormatString( "Gamepad added: %d - %s (%s, %s)", pad.id, name, path.c_str(),
                (pEntry != nullptr) ? ("mapping \"" + pEntry->name + "\"").c_str() : "guessed mapping" ) );

            deviceVec.push_back( std::move( device ) );
        }
    }
}


//
//  DESC: Close a device and remove its pad
//
void CGamepadMgr::closeDevice( size_t index )
{
    close( m_spPlatform->deviceVec[index].fd );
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

        // Nodes added or removed
        if( m_spPlatform->inotifyFd >= 0 )
        {
            alignas(inotify_event) char buf[4096];
            ssize_t size;
            while( (size = read( m_spPlatform->inotifyFd, buf, sizeof(buf) )) > 0 )
            {
                for( ssize_t offset = 0; offset < size; )
                {
                    const inotify_event * pEvent = reinterpret_cast<const inotify_event *>(buf + offset);

                    if( (pEvent->len > 0) && IsEventNode( pEvent->name ) )
                    {
                        const std::string path = std::string(INPUT_DIR) + "/" + pEvent->name;

                        if( (pEvent->mask & (IN_CREATE | IN_ATTRIB | IN_MOVED_TO)) != 0 )
                        {
                            openDevice( path );
                        }
                        else
                        {
                            for( size_t i = deviceVec.size(); i-- > 0; )
                            {
                                if( deviceVec[i].path == path )
                                    closeDevice( i );
                            }
                        }
                    }

                    offset += sizeof(inotify_event) + pEvent->len;
                }
            }
        }

        // Input. A read error other than "nothing to read" means the pad is gone.
        for( size_t i = deviceVec.size(); i-- > 0; )
        {
            SDevice & device = deviceVec[i];

            input_event eventAry[64];
            ssize_t size;
            while( (size = read( device.fd, eventAry, sizeof(eventAry) )) > 0 )
            {
                const size_t count = size / sizeof(input_event);
                for( size_t j = 0; j < count; ++j )
                {
                    const input_event & event = eventAry[j];

                    if( event.type == EV_KEY )
                        SetKey( device, event.code, event.value != 0 );

                    else if( event.type == EV_ABS )
                        SetAbs( device, event.code, event.value );
                }
            }

            if( (size < 0) && (errno != EAGAIN) && (errno != EINTR) )
            {
                closeDevice( i );
            }
            else
            {
                BuildState( device, m_padVec[i].rawState );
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
    if( m_spPlatform != nullptr )
    {
        for( auto & device : m_spPlatform->deviceVec )
            close( device.fd );

        if( m_spPlatform->inotifyFd >= 0 )
            close( m_spPlatform->inotifyFd );

        m_spPlatform.reset();
    }

    m_padVec.clear();
}


//
//  DESC: Destructor
//
CGamepadMgr::~CGamepadMgr()
{
    cleanup();
}
