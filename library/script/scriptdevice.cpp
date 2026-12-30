
//
//  FILE:  scriptdevice.cpp
//  DESC:  CDevice AngelScript registration
//

// Physical component dependency
#include <script/scriptdevice.h>

// Game lib dependencies
#include <system/device.h>
#include <system/iframebuffer.h>
#include <softwareRender/softwareRender.h>
#include <strategy/strategymanager.h>
#include <gui/menumanager.h>
#include <utilities/exceptionhandling.h>
#include <script/scriptmanager.h>
#include <script/scriptglobals.h>

// AngelScript lib dependencies
#include <angelscript.h>
#include <autowrapper/aswrappedcall.h>
#include <scriptarray/scriptarray.h>

namespace NScriptDevice
{
    //
    //  DESC: Get the window sizes the player can pick, smallest first
    //
    void GetScreenResolutions( asIScriptGeneric * pScriptGen )
    {
        const std::vector< CSize<int> > resVec = CDevice::Instance().GetScreenResolutions();

        asITypeInfo * pArrayType = CScriptMgr::Instance().getPtrToTypeInfo( "array<CSize>" );
        CScriptArray * pArray = CScriptArray::Create( pArrayType, (asUINT)resVec.size() );

        for( size_t i = 0; i < resVec.size(); ++i )
        {
            CSize<float> size( resVec[i] );
            pArray->SetValue( (asUINT)i, &size );
        }

        // The return holds its own reference to a handle, so give up the one Create() made
        pScriptGen->SetReturnObject( pArray );
        pArray->Release();
    }

    //
    //  DESC: Render a frame as CGame does: clear the back buffer and the
    //        stencil masks, render the active strategies, then the menus,
    //        apply the fade's additive color, and flip. Throws during a
    //        strategy pass.
    //
    void Render( CDevice & )
    {
        if( CStrategyMgr::Instance().isInPass() )
            throw NExcept::CCriticalException( "Device Error!",
                "StrategyMgr update(), transform(), clear(), and Device.render() can't be called during a strategy pass." );

        // The frame buffer changes when the window resizes, so get it each frame
        IFrameBuffer * pFrameBuffer = CDevice::Instance().GetFrameBuffer();

        CSoftwareRender::Instance().setSurface( pFrameBuffer );
        pFrameBuffer->Clear();
        CSoftwareRender::Instance().clearStencilBuffer();

        CStrategyMgr::Instance().render();
        CMenuMgr::Instance().render();

        CSoftwareRender::Instance().applyAdditiveColor();
        pFrameBuffer->Flip();
    }

    //
    //  DESC: Set a 2D viewport from a design-space rect (x, y, width, height,
    //        from the top left), mapped through the aspect-locked display rect
    //
    void SetViewport( asIScriptGeneric * pScriptGen )
    {
        const float x = pScriptGen->GetArgFloat(0);
        const float y = pScriptGen->GetArgFloat(1);
        const float width = pScriptGen->GetArgFloat(2);
        const float height = pScriptGen->GetArgFloat(3);

        CDevice::Instance().SetViewport( x, y, width, height );
    }

    //
    //  DESC: Restore the full 2D display viewport
    //
    void ClearViewport( CDevice & )
    {
        CDevice::Instance().ClearViewport();
    }

    //
    //  DESC: Register the class with AngelScript. Register CSize first.
    //        The game creates the device, so the Vulkan engine's create
    //        isn't registered; beginFrame/endFrame are Vulkan only.
    //        The window answers size changes with EVENT_WINDOW_RESIZE.
    //
    void Register()
    {
        using namespace NScriptGlobals; // Used for Throw

        asIScriptEngine * pEngine = CScriptMgr::Instance().getEnginePtr();

        // Register type
        Throw( pEngine->RegisterObjectType( "CDevice", 0, asOBJ_REF|asOBJ_NOCOUNT) );

        Throw( pEngine->RegisterObjectMethod("CDevice", "void showWindow(bool visible = true)", WRAP_MFN(CDevice, ShowWindow),    asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CDevice", "void setFullScreen(bool)",             WRAP_MFN(CDevice, SetFullScreen), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CDevice", "void changeResolution(const CSize &in, bool)", WRAP_MFN(CDevice, ChangeResolution), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CDevice", "void render()",                        WRAP_OBJ_LAST(Render),            asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CDevice", "void setViewport(float, float, float, float)", asFUNCTION(SetViewport),   asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CDevice", "void clearViewport()",                 WRAP_OBJ_LAST(ClearViewport),     asCALL_GENERIC) );

        Throw( pEngine->RegisterGlobalFunction("array<CSize> @ GetScreenResolutions()", asFUNCTION(GetScreenResolutions), asCALL_GENERIC) );

        // Set this object registration as a global property to simulate a singleton
        Throw( pEngine->RegisterGlobalProperty("CDevice Device", &CDevice::Instance()) );
    }
}
