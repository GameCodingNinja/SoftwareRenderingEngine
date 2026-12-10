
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
#include <softwareRender/softwareRender.h>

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

    const auto & lights = CLightMgr::Instance().get("(default)");
    m_logo.setLights(lights);
    m_cube.setLights(lights);

    m_background.setRot( CPoint<float>(180,0,0) );

    // Pause menu: background, buttons, slider and arrows
    const CPoint<float> menu( -560, 0, 0 );
    addSprite( m_pauseMenu, "(menu)", "pause_menu_bg", menu );
    addSprite( m_pauseMenu, "(menu)", "275x55_button_solid", menu + CPoint<float>(0, 120, 0) );
    addSprite( m_pauseMenu, "(menu)", "275x55_button_frame", menu + CPoint<float>(0, 120, 0) );
    addSprite( m_pauseMenu, "(menu)", "275x55_button_solid", menu + CPoint<float>(0, 50, 0) );
    addSprite( m_pauseMenu, "(menu)", "275x55_button_frame", menu + CPoint<float>(0, 50, 0) );
    addSprite( m_pauseMenu, "(menu)", "230x10_slider_frame", menu + CPoint<float>(0, -40, 0) );
    addSprite( m_pauseMenu, "(menu)", "button_slider", menu + CPoint<float>(40, -40, 0) );
    addSprite( m_pauseMenu, "(menu)", "arrow_button_solid", menu + CPoint<float>(-100, -120, 0) );
    addSprite( m_pauseMenu, "(menu)", "arrow_button_frame", menu + CPoint<float>(-100, -120, 0) );
    addSprite( m_pauseMenu, "(menu)", "arrow_button_face", menu + CPoint<float>(-100, -120, 0) );
    addSprite( m_pauseMenu, "(menu)", "arrow_button_solid", menu + CPoint<float>(100, -120, 0) );
    addSprite( m_pauseMenu, "(menu)", "arrow_button_frame", menu + CPoint<float>(100, -120, 0) );
    addSprite( m_pauseMenu, "(menu)", "arrow_button_face", menu + CPoint<float>(100, -120, 0) ).setRot( CPoint<float>(0, 0, 180) );
    addSprite( m_pauseMenu, "(menu)", "28x28_button_solid", menu + CPoint<float>(0, -120, 0) );
    addSprite( m_pauseMenu, "(menu)", "28x28_button_frame", menu + CPoint<float>(0, -120, 0) );

    // Clipped group: a menu background and a button cut by the clip rect
    const CPoint<float> clip( -100, -250, 0 );
    addSprite( m_clipGroup, "(menu)", "settings_menu_bg", clip );
    addSprite( m_clipGroup, "(menu)", "145x55_button_solid", clip + CPoint<float>(-90, 60, 0) );
    addSprite( m_clipGroup, "(menu)", "145x55_button_frame", clip + CPoint<float>(-90, 60, 0) );

    // Stencil masked group: the logo writes the mask, then a background and
    // the key binding button (with its .2dm dividers) only draw inside it
    const CPoint<float> mask( 560, 0, 0 );
    addSprite( m_maskGroup, "(run)", "logo_mask", mask );
    addSprite( m_maskGroup, "(run)", "masked_background", mask );
    addSprite( m_maskGroup, "(menu)", "key_binding_button_solid", mask + CPoint<float>(0, -60, 0) );
    addSprite( m_maskGroup, "(menu)", "key_binding_button_frame", mask + CPoint<float>(0, -60, 0) );

}	// Constructer


//
//  DESC: Add a GUI test sprite from the (menu) or (run) group
//
CSprite & CRunState::addSprite( std::deque<CSprite> & spriteDeq, const std::string & group, const std::string & name, const CPoint<float> & pos )
{
    CSprite & rSprite = spriteDeq.emplace_back( CObjectDataMgr::Instance().getData( group, name ) );
    rSprite.setPos( pos );

    return rSprite;
}


//
//  DESC: Update objects that require them
//
void CRunState::Update()
{
    const float elapsed = CHighResTimer::Instance().GetElapsedTime();
    //m_background.incRot( CPoint<float>(0,0,0.2f * elapsed) );

    m_logo.incRot( CPoint<float>(0, 0.1f * elapsed, 0) );
    m_cube.incRot( CPoint<float>(0.1f * elapsed, 0.1f * elapsed, 0.1f * elapsed) );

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

    for( auto & sprite : m_pauseMenu )
        sprite.transform();

    for( auto & sprite : m_clipGroup )
        sprite.transform();

    for( auto & sprite : m_maskGroup )
        sprite.transform();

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

    // The GUI test draws render with one strip dispatch per batch
    CSoftwareRender & rRender = CSoftwareRender::Instance();
    rRender.begin2DBatch();

    for( auto & sprite : m_pauseMenu )
        sprite.render( m_orthoCam );

    for( auto & sprite : m_maskGroup )
        sprite.render( m_orthoCam );

    rRender.end2DBatch();

    // The clip rect is in window pixels, so convert it every frame to follow resizes
    const CPoint<float> clipTopLeft = m_orthoCam.toScreenCoord( CPoint<float>(-180, -80, 0) );
    const CPoint<float> clipBottomRight = m_orthoCam.toScreenCoord( CPoint<float>(120, -400, 0) );

    rRender.begin2DBatch();
    rRender.setClipRect( CRect<int>( (int)clipTopLeft.x, (int)clipTopLeft.y, (int)clipBottomRight.x, (int)clipBottomRight.y ) );

    for( auto & sprite : m_clipGroup )
        sprite.render( m_orthoCam );

    rRender.end2DBatch();
    rRender.clearClipRect();

}	// Render

