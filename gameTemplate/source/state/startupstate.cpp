
//
//  FILE:  startupstate.cpp
//  DESC:  CStartUpState Class State. Shows the startup screen
//         while the rest of the assets load on a thread.
//

// Physical component dependency
#include "startupstate.h"

// Game lib dependencies
#include <objectdata/objectdatamanager.h>
#include <managers/cameramanager.h>
#include <managers/lightmanager.h>
#include <managers/fontmanager.h>
#include <managers/actionmanager.h>
#include <sound/soundmanager.h>
#include <script/scriptmanager.h>
#include <script/scriptglobals.h>
#include <script/scriptsize.h>
#include <script/scriptpoint.h>
#include <script/scriptcolor.h>
#include <script/scriptbitmask.h>
#include <script/scripttimer.h>
#include <script/scripthighresolutiontimer.h>
#include <script/scriptsettings.h>
#include <script/scriptdevice.h>
#include <script/scriptsound.h>
#include <script/scriptsprite.h>
#include <utilities/genfunc.h>
#include <utilities/exceptionhandling.h>

// Game dependencies
#include "runstate.h"

// AngelScript lib dependencies
#include <scriptstdstring/scriptstdstring.h>
#include <scriptarray/scriptarray.h>

// Standard lib dependencies
#include <exception>

// State event sent from the load thread when it's done, or when it failed
constexpr uint32_t ESE_THREAD_LOAD_COMPLETE = EVENT_USER;

//
//  DESC: Constructer. Load and show the startup screen, then load
//        the rest of the assets on a thread.
//
CStartUpState::CStartUpState()
    : m_orthoCam( CCameraMgr::Instance().getDefault() ),
      m_changeState(false)
{
    // Load the startup screen assets
    CObjectDataMgr::Instance().LoadListTable( "data/objects/2d/objectDataList/dataListTable.lst" );
    CObjectDataMgr::Instance().LoadGroup( "(startup)" );

    m_upLogo = std::make_unique<CSprite>( CObjectDataMgr::Instance().getData( "(startup)", "logo" ) );

    // No actions until the load thread has the key and mouse bindings.
    // CActionMgr::handleEvent() doesn't read the bindings while it's off.
    CActionMgr::Instance().enableAction( false );

    // Load the rest while the game loop draws the startup screen
    m_loadThread = std::jthread( &CStartUpState::AssetLoad, this );

}	// Constructer


//
//  DESC: Destructer
//
CStartUpState::~CStartUpState()
{
    // Wait for the load thread before freeing anything it might still use
    if( m_loadThread.joinable() )
        m_loadThread.join();

    // Free the startup screen assets. The sprite goes before its data.
    m_upLogo.reset();
    CObjectDataMgr::Instance().FreeGroup( "(startup)" );

}	// Destructer


//
//  DESC: Load the assets. Runs on the load thread.
//  NOTE: Only load what the main thread doesn't touch while it runs.
//        Sounds load on the main thread when this is done because
//        CSoundMgr::update() walks the sound groups every frame.
//
void CStartUpState::AssetLoad()
{
    try
    {
        // Load the fonts first; menus and text need them
        CFontMgr::Instance().load( "data/textures/fonts/font.lst" );

        // Load the key and mouse bindings
        CActionMgr::Instance().loadFromFile( "data/settings/controllerMapping.cfg" );

        // Create the script engine and register the bindings in dependency order.
        // Nothing runs a script until this thread is done.
        CScriptMgr::Instance().init();
        RegisterStdString( CScriptMgr::Instance().getEnginePtr() );
        RegisterScriptArray( CScriptMgr::Instance().getEnginePtr(), true );
        RegisterStdStringUtils( CScriptMgr::Instance().getEnginePtr() );
        NScriptGlobals::Register();
        NScriptSize::Register();
        NScriptPoint::Register();
        NScriptColor::Register();
        NScriptBitmask::Register();
        NScriptTimer::Register();
        NScriptHighResolutionTimer::Register();
        NScriptSettings::Register();
        NScriptDevice::Register();
        NScriptSound::Register();
        NScriptSprite::Register();

        // Load the list tables
        CObjectDataMgr::Instance().LoadListTable( "data/objects/3d/objectDataList/dataListTable.lst" );
        CLightMgr::Instance().LoadListTable( "data/objects/lightDataList/dataListTable.lst" );
        CScriptMgr::Instance().LoadListTable( "data/objects/scripts/scriptListTable.lst" );

        // Build the scripts before the objects whose script lists name them
        CScriptMgr::Instance().loadGroup( "(test)" );

        // Load the run state assets
        CRunState::Load();
    }
    catch( NExcept::CCriticalException & ex )
    {
        m_errorTitle = ex.GetErrorTitle();
        m_errorMsg = ex.GetErrorMsg();
    }
    catch( std::exception const & ex )
    {
        m_errorTitle = "Standard Exception";
        m_errorMsg = ex.what();
    }
    catch(...)
    {
        m_errorTitle = "Unknown Error";
        m_errorMsg = "Something bad happened and I'm not sure what it was.";
    }

    // Let the main thread know the load is done (the event queue
    // also makes the error messages safe for it to read)
    NGenFunc::DispatchEvent( ESE_THREAD_LOAD_COMPLETE );

}   // AssetLoad


//
//  DESC: Handle events
//
void CStartUpState::HandleEvent( const CEvent & rEvent )
{
    if( rEvent.type == ESE_THREAD_LOAD_COMPLETE )
    {
        // Rethrow any error from the load thread
        if( !m_errorMsg.empty() )
            throw NExcept::CCriticalException( m_errorTitle, m_errorMsg );

        // Load the sound list table and initial sound groups.
        // The music group starts the title music through playOnLoad.
        CSoundMgr::Instance().LoadListTable( "data/sound/soundListTable.lst" );
        CSoundMgr::Instance().loadGroup( "(menu)" );
        CSoundMgr::Instance().loadGroup( "(music)" );

        // The bindings are loaded
        CActionMgr::Instance().enableAction( true );

        m_changeState = true;
    }

}   // HandleEvent


//
//  DESC: Transform the game objects
//
void CStartUpState::Transform()
{
    m_upLogo->transform();

}	// Transform


//
//  DESC: 2D/3D Render of game content
//
void CStartUpState::render()
{
    m_upLogo->render( m_orthoCam );

}	// Render


//
//  DESC: Is the state done
//
bool CStartUpState::DoStateChange()
{
    return m_changeState;

}	// DoStateChange
