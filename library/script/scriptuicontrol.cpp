
//
//  FILE:  scriptuicontrol.cpp
//  DESC:  CUIControl AngelScript registration. For now only the
//         type, so control scripts can take a uiControl; phase 7
//         adds its methods.
//

// Physical component dependency
#include <script/scriptuicontrol.h>

// Game lib dependencies
#include <script/scriptmanager.h>
#include <script/scriptglobals.h>

// AngelScript lib dependencies
#include <angelscript.h>

namespace NScriptUIControl
{
    //
    //  DESC: Register the class with AngelScript
    //
    void Register()
    {
        using namespace NScriptGlobals; // Used for Throw

        asIScriptEngine * pEngine = CScriptMgr::Instance().getEnginePtr();

        Throw( pEngine->RegisterObjectType( "uiControl", 0, asOBJ_REF|asOBJ_NOCOUNT) );
    }
}
