
/************************************************************************
*    FILE NAME:       scriptdevice.cpp
*
*    DESCRIPTION:     CDevice AngelScript registration
************************************************************************/

// Physical component dependency
#include <script/scriptdevice.h>

// Game lib dependencies
#include <system/device.h>
#include <script/scriptmanager.h>
#include <script/scriptglobals.h>

// AngelScript lib dependencies
#include <angelscript.h>
#include <autowrapper/aswrappedcall.h>

namespace NScriptDevice
{
    /************************************************************************
    *    DESC:  Register the class with AngelScript. CGame creates the
    *           device, and resizes go through EVENT_WINDOW_RESIZE, so the
    *           Vulkan engine's create and changeResolution aren't
    *           registered; its other methods are Vulkan only.
    ************************************************************************/
    void Register()
    {
        using namespace NScriptGlobals; // Used for Throw

        asIScriptEngine * pEngine = CScriptMgr::Instance().getEnginePtr();

        // Register type
        Throw( pEngine->RegisterObjectType( "CDevice", 0, asOBJ_REF|asOBJ_NOCOUNT) );

        Throw( pEngine->RegisterObjectMethod("CDevice", "void showWindow(bool visible = true)", WRAP_MFN(CDevice, ShowWindow),    asCALL_GENERIC) );
        // The window manager answers with EVENT_WINDOW_RESIZE
        Throw( pEngine->RegisterObjectMethod("CDevice", "void setFullScreen(bool)",             WRAP_MFN(CDevice, SetFullScreen), asCALL_GENERIC) );

        // Set this object registration as a global property to simulate a singleton
        Throw( pEngine->RegisterGlobalProperty("CDevice Device", &CDevice::Instance()) );
    }
}
