
//
//  FILE:  runstate.cpp
//  DESC:  CRunState Class State. Runs the game for the
//         rest of the session.
//

// Physical component dependency
#include "runstate.h"

// Game lib dependencies
#include <objectdata/objectdata2d.h>
#include <objectdata/objectdatamanager.h>
#include <utilities/highresolutiontimer.h>
#include <managers/cameramanager.h>
#include <managers/lightmanager.h>
#include <gui/menumanager.h>

//
//  DESC: Load the run state assets. Called from the startup state
//        after the list tables are loaded.
//
void CRunState::Load()
{
    // Load all of the meshes and materials in these groups
    CObjectDataMgr::Instance().LoadGroup( "(run)" );
    CObjectDataMgr::Instance().LoadGroup( "(3d)" );
    CObjectDataMgr::Instance().LoadGroup( "(menu)" );

    CLightMgr::Instance().LoadGroup( "(default)" );

}   // Load


//
//  DESC: Constructer
//
CRunState::CRunState()
    : m_background( CObjectDataMgr::Instance().getData( "(run)", "background" ) ),
      m_background2( CObjectDataMgr::Instance().getData( "(run)", "background2" ) ),
      m_background3( CObjectDataMgr::Instance().getData( "(run)", "background2" ) ),
      m_enemy( CObjectDataMgr::Instance().getData( "(run)", "enemy" ) ),
      m_logo( CObjectDataMgr::Instance().getData( "(3d)", "logo" ) ),
      m_cube( CObjectDataMgr::Instance().getData( "(3d)", "cube" ) ),
      m_orthoCam( CCameraMgr::Instance().getDefault() ),
      m_perspCam( CCameraMgr::Instance().get("3d") )
{
    //m_background.setRot( CPoint<float>(0,0,65) );
    //m_background.setPos( CPoint<float>(0,-400,0) );
    //m_background.setPos( CPoint<float>(-400,0,0) );
    //m_background.setScale( CPoint<float>(.5,.5,0) );

    m_background.setPos( CPoint<float>( -50,0,0) );
    m_background2.setPos( CPoint<float>( 300,300,0) );
    m_background3.setPos( CPoint<float>( 300,-300,0) );
    m_enemy.setPos( CPoint<float>( -200,0,0) );
    m_logo.setPos( CPoint<float>( -1.5, 0, -6) );
    m_logo.setScale( CPoint<float>(2, 2, 2) );
    m_cube.setPos( CPoint<float>( 1.4, 0, -6) );
    m_cube.setScale( CPoint<float>(.8, .8, .8) );

    m_background.setRot( CPoint<float>(180,0,0) );

}	// Constructer


//
//  DESC: Set the lights and open the pause menu
//
void CRunState::Init()
{
    const auto & lights = CLightMgr::Instance().get("(default)");
    m_logo.setLights(lights);
    m_cube.setLights(lights);

    // Start paused behind the pause menu. The gameplay starts when it closes.
    CMenuMgr::Instance().activateTree( "pause_tree" );
    CMenuMgr::Instance().transitionMenu( "pause_tree" );
    CMenuMgr::Instance().allow();

}	// Init


//
//  DESC: Handle events
//
void CRunState::HandleEvent( const CEvent & rEvent )
{
    CMenuMgr::Instance().handleEvent( rEvent );

    // The window lost the focus: pause the game behind the pause menu
    if( (rEvent.type == EVENT_WINDOW_FOCUS_LOST) && !CMenuMgr::Instance().isActive() )
        CMenuMgr::Instance().transitionMenu( "pause_tree" );

}	// HandleEvent


//
//  DESC: Update objects that require them
//
void CRunState::Update()
{
    CMenuMgr::Instance().update();

    // The gameplay stops while a menu is up
    if( !CMenuMgr::Instance().isActive() )
    {
        const float elapsed = CHighResTimer::Instance().GetElapsedTime();
        //m_background.incRot( CPoint<float>(0,0,0.2f * elapsed) );

        m_logo.incRot( CPoint<float>(0, 0.1f * elapsed, 0) );
        m_cube.incRot( CPoint<float>(0.1f * elapsed, 0.1f * elapsed, 0.1f * elapsed) );
    }

}	// Update


//
//  DESC: Transform the game objects
//
void CRunState::Transform()
{
    m_background.transform();
    m_background2.transform();
    m_background3.transform();
    m_enemy.transform();
    m_logo.transform();
    m_cube.transform();

    CMenuMgr::Instance().transform();

}	// Transform


//
//  DESC: 2D/3D Render of game content
//
void CRunState::render()
{
    m_background.render( m_orthoCam );
    m_background2.render( m_orthoCam );
    m_background3.render( m_orthoCam );
    //m_enemy.render( m_orthoCam );

    m_logo.render( m_perspCam );
    m_cube.render( m_perspCam );

    // The menus draw on top
    CMenuMgr::Instance().render();

}	// Render

