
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
#include <managers/actionmanager.h>
#include <gui/menumanager.h>
#include <utilities/genfunc.h>
#include <softwareRender/softwareRender.h>
#include <common/fontproperties.h>
#include <common/ivisualcomponent.h>
#include <common/color.h>
#include <utilities/xmlParser.h>

// Standard lib dependencies
#include <cstdio>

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
      m_perspCam( CCameraMgr::Instance().get("3d") ),
      m_pFrameCounter( nullptr ),
      m_frameCount( 0 )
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

    // Text: button labels on the pause menu
    addSprite( m_textGroup, "(menu)", "label_font", menu + CPoint<float>(0, 120, 0) ).setFontProperties( CFontProperties("dejavu_sans_reg_40") );
    m_textGroup.back().createFontString( "Continue" );
    addSprite( m_textGroup, "(menu)", "label_font", menu + CPoint<float>(0, 50, 0) ).setFontProperties( CFontProperties("dejavu_sans_reg_40") );
    m_textGroup.back().createFontString( "Settings" );

    // Text: left, center, and right alignment around the marker line
    const CPoint<float> align( -330, 380, 0 );
    CSprite & rMarker = addSprite( m_textGroup, "(menu)", "28x28_button_solid", align + CPoint<float>(0, -60, 0) );
    rMarker.setScale( CPoint<float>(2.f / 26.f, 180.f / 26.f, 1) );
    rMarker.GetVisualComponent()->setColor( CColor<float>(1, 1, 1, 1) );
    addSprite( m_textGroup, "(menu)", "label_font", align ).setFontProperties( CFontProperties("dejavu_sans_bold_45", NDefs::EHA_HORZ_LEFT) );
    m_textGroup.back().createFontString( "Left aligned" );
    addSprite( m_textGroup, "(menu)", "label_font", align + CPoint<float>(0, -60, 0) ).setFontProperties( CFontProperties("dejavu_sans_cond_45") );
    m_textGroup.back().createFontString( "Center aligned" );
    addSprite( m_textGroup, "(menu)", "label_font", align + CPoint<float>(0, -120, 0) ).setFontProperties( CFontProperties("dejavu_sans_reg_45", NDefs::EHA_HORZ_RIGHT) );
    m_textGroup.back().createFontString( "Right aligned" );

    // Text: real newlines, and a long line wrapped at 380 pixels
    addSprite( m_textGroup, "(menu)", "label_font", CPoint<float>(-780, -360, 0) ).setFontProperties( CFontProperties("dejavu_sans_cond_26", NDefs::EHA_HORZ_LEFT) );
    m_textGroup.back().createFontString( "First line\nThe second line is longer\nThird" );
    CFontProperties wrapProp( "dejavu_sans_reg_32", NDefs::EHA_HORZ_LEFT, NDefs::EVA_VERT_TOP );
    wrapProp.m_lineWrapWidth = 380;
    addSprite( m_textGroup, "(menu)", "label_font", CPoint<float>(-450, -300, 0) ).setFontProperties( wrapProp );
    m_textGroup.back().createFontString( "This sentence is long enough that it wraps at a space onto more lines." );

    // Text: changed every frame
    m_pFrameCounter = &addSprite( m_textGroup, "(menu)", "label_font", CPoint<float>(780, 420, 0) );
    m_pFrameCounter->setFontProperties( CFontProperties("dejavu_sans_bold_50", NDefs::EHA_HORZ_RIGHT) );
    m_pFrameCounter->GetVisualComponent()->setColor( CColor<float>(1, 1, 1, 1) );

    // Scripts: the top button fades and pulses, the second button cycles its
    // hue, and the "Settings" label gets its text from a script and blinks
    addScripts( m_pauseMenu[1], R"x(<script fade="Test_FadeAndColor" group="(test)" prepareOnInit="true"/>)x" );
    addScripts( m_pauseMenu[2], R"x(<script fade="Test_FadeAndColor" group="(test)" prepareOnInit="true"/>)x" );
    addScripts( m_pauseMenu[3], R"x(<script hue="Test_HueCycle" group="(test)" prepareOnInit="true"/>)x" );
    addScripts( m_textGroup[1],
        R"x(<script init="Test_LabelInit" group="(test)" prepareOnInit="true" forceUpdate="true"/>)x"
        R"x(<script blink="Test_Blink" group="(test)" prepareOnInit="true"/>)x" );


    // Start paused behind the pause menu. The gameplay starts when it closes.
    CMenuMgr::Instance().activateTree( "pause_tree" );
    CMenuMgr::Instance().transitionMenu( "pause_tree" );
    CMenuMgr::Instance().allow();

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
//  DESC: Load a script test sprite's <script> lines and prepare its init scripts
//
void CRunState::addScripts( CSprite & rSprite, const std::string & scripts )
{
    const std::string xml = "<sprite><scriptList>" + scripts + "</scriptList></sprite>";
    rSprite.loadScriptFromNode( XMLNode::parseString( xml.c_str(), "sprite" ) );
    rSprite.prepareOnInit();
}


//
//  DESC: Print the actions of key, mouse button, and wheel events (input test)
//
void CRunState::HandleEvent( const CEvent & rEvent )
{
    CMenuMgr::Instance().handleEvent( rEvent );

    // The window lost the focus: pause the game behind the pause menu
    if( (rEvent.type == EVENT_WINDOW_FOCUS_LOST) && !CMenuMgr::Instance().isActive() )
        CMenuMgr::Instance().transitionMenu( "pause_tree" );

    const CActionMgr & rActionMgr = CActionMgr::Instance();
    std::string msg;

    if( (rEvent.type == EVENT_KEY_DOWN) || (rEvent.type == EVENT_KEY_UP) )
    {
        const std::string & keyName = rActionMgr.getKeyName( NDefs::KEYBOARD, rEvent.key.keyCode );
        msg = NGenFunc::FormatString( "%s %s (0x%x)%s",
            (rEvent.type == EVENT_KEY_DOWN) ? "KEY DOWN" : "KEY UP",
            keyName.empty() ? "(no name)" : keyName.c_str(), rEvent.key.keyCode,
            rEvent.key.repeat ? " repeat" : "" );
    }
    else if( (rEvent.type == EVENT_MOUSE_BUTTON_DOWN) || (rEvent.type == EVENT_MOUSE_BUTTON_UP) )
    {
        const std::string & buttonName = rActionMgr.getKeyName( NDefs::MOUSE, rEvent.button.button );
        msg = NGenFunc::FormatString( "%s %s (%d) at %d, %d",
            (rEvent.type == EVENT_MOUSE_BUTTON_DOWN) ? "MOUSE DOWN" : "MOUSE UP",
            buttonName.empty() ? "(no name)" : buttonName.c_str(), (int)rEvent.button.button,
            rEvent.button.x, rEvent.button.y );
    }
    else if( rEvent.type == EVENT_MOUSE_WHEEL )
    {
        msg = NGenFunc::FormatString( "MOUSE WHEEL x %.2f, y %.2f at %d, %d",
            rEvent.wheel.x, rEvent.wheel.y, rEvent.wheel.mouseX, rEvent.wheel.mouseY );
    }

    if( !msg.empty() )
    {
        // List the actions the event hit
        const uint64_t mask = rActionMgr.getActionMask();
        for( int actionId = 0; actionId < 64; ++actionId )
        {
            if( (mask >> actionId) & 1 )
            {
                msg += NGenFunc::FormatString( "  [%s %s]", rActionMgr.getActionName( actionId ).c_str(),
                    (rActionMgr.getActionPress() == NDefs::EAP_DOWN) ? "down" : "up" );
            }
        }

        NGenFunc::PostDebugMsg( msg );
    }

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

        // Run the test sprites' scripts
        for( auto & sprite : m_pauseMenu )
            sprite.Update();

        for( auto & sprite : m_textGroup )
            sprite.Update();

        // A new string every frame
        char frameStr[32];
        std::snprintf( frameStr, sizeof(frameStr), "Frame %u", ++m_frameCount );
        m_pFrameCounter->createFontString( frameStr );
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

    for( auto & sprite : m_pauseMenu )
        sprite.transform();

    for( auto & sprite : m_clipGroup )
        sprite.transform();

    for( auto & sprite : m_maskGroup )
        sprite.transform();

    for( auto & sprite : m_textGroup )
        sprite.transform();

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

    // The GUI test draws render with one strip dispatch
    CSoftwareRender & rRender = CSoftwareRender::Instance();

    // The clip rect is in window pixels, so convert it every frame to follow resizes
    const CPoint<float> clipTopLeft = m_orthoCam.toScreenCoord( CPoint<float>(-180, -80, 0) );
    const CPoint<float> clipBottomRight = m_orthoCam.toScreenCoord( CPoint<float>(120, -400, 0) );

    rRender.begin2DBatch();
    rRender.setClipRect( CRect<int>( (int)clipTopLeft.x, (int)clipTopLeft.y, (int)clipBottomRight.x, (int)clipBottomRight.y ) );

    for( auto & sprite : m_clipGroup )
        sprite.render( m_orthoCam );

    // The clip rect is saved with each triangle, so the batch can go on unclipped
    rRender.clearClipRect();

    for( auto & sprite : m_pauseMenu )
        sprite.render( m_orthoCam );

    for( auto & sprite : m_maskGroup )
        sprite.render( m_orthoCam );

    for( auto & sprite : m_textGroup )
        sprite.render( m_orthoCam );

    rRender.end2DBatch();

    // The menus draw on top in their own batch
    CMenuMgr::Instance().render();

}	// Render

