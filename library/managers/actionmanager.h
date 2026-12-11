
//
//  FILE:  actionmanager.h
//  DESC:  Maps keyboard and mouse input to actions, such as "menu_select",
//         from controllerMapping.cfg
//

#ifndef __action_manager_h__
#define __action_manager_h__

// Game lib dependencies
#include <common/defs.h>
#include <common/point.h>
#include <system/event.h>

// Standard lib dependencies
#include <string>
#include <vector>
#include <array>
#include <map>
#include <cstdint>

// Forward declaration(s)
struct XMLNode;

class CActionMgr
{
public:

    // Get the instance of the singleton class
    static CActionMgr & Instance()
    {
        static CActionMgr actionMgr;
        return actionMgr;
    }

    // Load the keyboard and mouse mappings, then the player's saved keys from the save file.
    // The gamepad section is only read for its action names.
    void loadFromFile( const std::string & filePath );

    // Save the player's keys (the configurable player visible bindings) to the save file
    void saveToFile();

    // Get the ID of an action, resolved once so events are tested with a bit check. Throws if unknown.
    int getActionId( const std::string & actionName ) const;

    // Get the name of an action
    const std::string & getActionName( int actionId ) const;

    // Find the actions this event hit. Call once per event, before anything asks about it.
    void handleEvent( const CEvent & rEvent );

    // Did the current event press or release this action
    bool wasAction( int actionId, NDefs::EActionPress actionPress = NDefs::EAP_DOWN ) const;

    // The actions the current event hit, one bit per action ID, and whether it was a press or release
    uint64_t getActionMask() const;
    NDefs::EActionPress getActionPress() const;

    // The last device used
    NDefs::EDeviceId getLastDeviceUsed() const;
    bool wasLastDeviceKeyboard() const;
    bool wasLastDeviceMouse() const;
    bool wasLastDeviceGamepad() const;
    void resetLastUsedDevice();

    // Mouse position in window pixels, and its motion from the last mouse event
    const CPoint<float> & getMouseAbsolutePos() const;
    const CPoint<float> & getMouseRelativePos() const;

    // Enable/Disable action handling
    void enableAction( bool value = true );
    bool isAction() const;

    // Get the display name of a key or mouse button, such as "LEFT SHIFT". Empty if it has none.
    const std::string & getKeyName( NDefs::EDeviceId deviceId, int keyCode ) const;

    // Get the key or button name bound to a player visible action, and whether the player can change it
    std::string getDeviceActionStr( NDefs::EDeviceId deviceId, const std::string & actionName, bool & configurable ) const;

    // Bind a key or button to a player visible action. Binding the key it already has unbinds it ("---").
    // Returns the new name, or empty when the action can't be changed.
    std::string resetAction( NDefs::EDeviceId deviceId, const std::string & actionName, int keyCode, bool & configurable );

    // Reset all the configurable bindings to their defaults and save them
    void resetKeyBindingsToDefault();

private:

    CActionMgr();
    ~CActionMgr(){}

    // A line of the mapping file
    struct SBinding
    {
        int actionId;
        std::string componentId;
        std::string defaultId;
        bool configurable;
        bool visible;
    };

    // A device's key names, bindings, and the actions each key code hits
    struct SDevice
    {
        std::map<const std::string, int> keyCodeMap;
        std::map<int, std::string> keyNameMap;
        std::vector<SBinding> bindingVec;
        std::vector<uint64_t> actionMaskVec;
    };

    // Add a key name
    void addKeyName( SDevice & device, const std::string & name, int keyCode );

    // Load the bindings of a playerHidden or playerVisible node
    void loadBindings( const XMLNode & xmlNode, SDevice * pDevice, bool visible );

    // Copy the player's saved keys onto the configurable player visible bindings
    void loadFromSaveFile();

    // Get the ID of an action, adding it if it's new
    int addAction( const std::string & actionName );

    // Rebuild the actions each key code hits from the bindings
    void rebuildActionMasks( SDevice & device );

    // Find the player visible binding of an action. Null if there's none.
    SBinding * findVisibleBinding( NDefs::EDeviceId deviceId, const std::string & actionName );
    const SBinding * findVisibleBinding( NDefs::EDeviceId deviceId, const std::string & actionName ) const;

    // Get the actions a key code hits
    uint64_t getActionMask( const SDevice & device, int keyCode ) const;

private:

    // Keyboard and mouse
    std::array<SDevice, 2> m_deviceAry;

    // Action names, indexed by action ID
    std::vector<std::string> m_actionNameVec;

    // The current event's actions
    uint64_t m_actionMask;
    NDefs::EActionPress m_actionPress;

    // Last device used
    NDefs::EDeviceId m_lastDeviceUsed;

    // Mouse position and motion
    CPoint<float> m_mouseAbsolutePos;
    CPoint<float> m_mouseRelativePos;

    // Flag to allow action handling
    bool m_allowAction;

    // Empty string returned for unnamed keys
    const std::string m_emptyStr;
};

#endif
