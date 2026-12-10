
//
//  FILE:  scriptobject.h
//  DESC:  Registers the CObject visible, position, rotation, and scale
//         methods on a script type, with the Vulkan engine's names
//

#ifndef __script_object_h__
#define __script_object_h__

// Game lib dependencies
#include <common/object.h>
#include <script/scriptglobals.h>

// AngelScript lib dependencies
#include <angelscript.h>
#include <autowrapper/aswrappedcall.h>

namespace NScriptObject
{
    // Register the methods on a type whose C++ class derives from CObject. Register CPoint first.
    inline void Register( asIScriptEngine * pEngine, const char * pType )
    {
        using namespace NScriptGlobals; // Used for Throw

        Throw( pEngine->RegisterObjectMethod(pType, "void setVisible(bool)",                                 WRAP_MFN(CObject, setVisible), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod(pType, "bool isVisible() const",                                WRAP_MFN(CObject, isVisible),  asCALL_GENERIC) );

        Throw( pEngine->RegisterObjectMethod(pType, "void setPos(CPoint &in)",                               WRAP_MFN_PR(CObject, setPos, (const CPoint<float> &), void),           asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod(pType, "void setPos(float x = 0, float y = 0, float z = 0)",    WRAP_MFN_PR(CObject, setPos, (float, float, float), void),             asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod(pType, "void incPos(CPoint &in)",                               WRAP_MFN_PR(CObject, incPos, (const CPoint<float> &), void),           asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod(pType, "void incPos(float x = 0, float y = 0, float z = 0)",    WRAP_MFN_PR(CObject, incPos, (float, float, float), void),             asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod(pType, "const CPoint & getPos() const",                         WRAP_MFN(CObject, getPos),                                             asCALL_GENERIC) );

        Throw( pEngine->RegisterObjectMethod(pType, "void setRot(CPoint &in, bool convertToRadians = true)", WRAP_MFN_PR(CObject, setRot, (const CPoint<float> &, bool), void),     asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod(pType, "void setRot(float x = 0, float y = 0, float z = 0, bool convertToRadians = true)", WRAP_MFN_PR(CObject, setRot, (float, float, float, bool), void), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod(pType, "void incRot(CPoint &in, bool convertToRadians = true)", WRAP_MFN_PR(CObject, incRot, (const CPoint<float> &, bool), void),     asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod(pType, "void incRot(float x = 0, float y = 0, float z = 0, bool convertToRadians = true)", WRAP_MFN_PR(CObject, incRot, (float, float, float, bool), void), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod(pType, "const CPoint & getRot() const",                         WRAP_MFN(CObject, getRot),                                             asCALL_GENERIC) );

        Throw( pEngine->RegisterObjectMethod(pType, "void setScale(CPoint &in)",                             WRAP_MFN_PR(CObject, setScale, (const CPoint<float> &), void),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod(pType, "void setScale(float x = 1, float y = 1, float z = 1)",  WRAP_MFN_PR(CObject, setScale, (float, float, float), void),           asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod(pType, "void incScale(CPoint &in)",                             WRAP_MFN_PR(CObject, incScale, (const CPoint<float> &), void),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod(pType, "void incScale(float x = 1, float y = 1, float z = 1)",  WRAP_MFN_PR(CObject, incScale, (float, float, float), void),           asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod(pType, "const CPoint & getScale() const",                       WRAP_MFN(CObject, getScale),                                           asCALL_GENERIC) );
    }
}

#endif
