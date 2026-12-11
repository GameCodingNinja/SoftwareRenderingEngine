
//
//  FILE:  scriptsprite.cpp
//  DESC:  CSprite AngelScript registration, and the CObject
//         type that object node scripts receive. Colors and alpha
//         are 0.0-1.0; an alpha over 1.5 is read as 0-255.
//  NOTE:  Font calls on a sprite that isn't a font throw, which
//         becomes a script exception through the script manager.
//

// Physical component dependency
#include <script/scriptsprite.h>

// Game lib dependencies
#include <sprite/sprite.h>
#include <script/scriptmanager.h>
#include <script/scriptglobals.h>
#include <script/scriptobject.h>

// AngelScript lib dependencies
#include <angelscript.h>
#include <autowrapper/aswrappedcall.h>

namespace NScriptSprite
{
    //
    //  DESC: Register the class with AngelScript. Register CColor and CPoint first.
    //
    void Register()
    {
        using namespace NScriptGlobals; // Used for Throw

        asIScriptEngine * pEngine = CScriptMgr::Instance().getEnginePtr();

        // The object an object node's script receives: visibility and transforms
        Throw( pEngine->RegisterObjectType( "CObject", 0, asOBJ_REF|asOBJ_NOCOUNT) );
        NScriptObject::Register( pEngine, "CObject" );

        // Register type
        Throw( pEngine->RegisterObjectType( "CSprite", 0, asOBJ_REF|asOBJ_NOCOUNT) );

        // Color and alpha
        Throw( pEngine->RegisterObjectMethod("CSprite", "void setColor(const CColor &in)",                  WRAP_MFN_PR(CSprite, setColor, (const CColor<float> &), void),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "void setColor(float, float, float, float)",        WRAP_MFN_PR(CSprite, setColor, (float, float, float, float), void),    asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "const CColor & getColor() const",                  WRAP_MFN(CSprite, getColor),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "void setDefaultColor()",                           WRAP_MFN(CSprite, setDefaultColor),  asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "const CColor & getDefaultColor() const",           WRAP_MFN(CSprite, getDefaultColor),  asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "void setAlpha(float, bool allowToExceed = false)", WRAP_MFN(CSprite, setAlpha),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "float getAlpha() const",                           WRAP_MFN(CSprite, getAlpha),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "void setDefaultAlpha()",                           WRAP_MFN(CSprite, setDefaultAlpha),  asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "float getDefaultAlpha() const",                    WRAP_MFN(CSprite, getDefaultAlpha),  asCALL_GENERIC) );

        // Visibility
        Throw( pEngine->RegisterObjectMethod("CSprite", "void setVisible(bool)",                            WRAP_MFN(CSprite, setVisible),       asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "bool isVisible() const",                           WRAP_MFN(CSprite, isVisible),        asCALL_GENERIC) );

        // Frames
        Throw( pEngine->RegisterObjectMethod("CSprite", "uint getFrameCount() const",                       WRAP_MFN(CSprite, getFrameCount),    asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "void setFrame(uint)",                              WRAP_MFN(CSprite, setFrame),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "uint getCurrentFrame() const",                     WRAP_MFN(CSprite, getCurrentFrame),  asCALL_GENERIC) );

        // Font sprites
        Throw( pEngine->RegisterObjectMethod("CSprite", "void createFontString(const string &in)",          WRAP_MFN(CSprite, createFontString), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "const string & getFontString() const",             WRAP_MFN(CSprite, getFontString),    asCALL_GENERIC) );
    }
}
