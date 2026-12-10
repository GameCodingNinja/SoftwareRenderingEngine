
//
//  FILE:  runstate.h
//  DESC:  CRunState Class State. Runs the game for the
//         rest of the session.
//

#ifndef __run_state_h__
#define __run_state_h__

// Physical component dependency
#include "igamestate.h"

// Game lib dependencies
#include <sprite/sprite.h>
#include <common/camera.h>
#include <common/point.h>

// Standard lib dependencies
#include <deque>
#include <string>


class CRunState : public iGameState
{
public:

    // Load the run state assets. Called from the startup state.
    static void Load();

    // Constructor
    CRunState();

    // Destructor
    virtual ~CRunState(){};

    // Print the actions of key, mouse button, and wheel events (input test)
    void HandleEvent( const CEvent & rEvent ) override;

    // Transform the game objects
    void Transform();

    // Update objects that require them
    void Update();

    // 2D/3D Render of game content
    void render();

private:

    // Add a GUI test sprite from the (menu) or (run) group
    CSprite & addSprite( std::deque<CSprite> & spriteDeq, const std::string & group, const std::string & name, const CPoint<float> & pos );

    // Load a script test sprite's <script> lines and prepare its init scripts
    void addScripts( CSprite & rSprite, const std::string & scripts );

    // Run state sprites
    CSprite m_background;
    CSprite m_background2;
    CSprite m_background3;
    CSprite m_enemy;
    CSprite m_logo;
    CSprite m_cube;

    // GUI test screen: a pause menu, a clipped group and a stencil masked group
    std::deque<CSprite> m_pauseMenu;
    std::deque<CSprite> m_clipGroup;
    std::deque<CSprite> m_maskGroup;

    // Text test: fonts, alignments, multi-line strings, and a string changed every frame
    std::deque<CSprite> m_textGroup;

    // Cameras (references to managed cameras so projection rebuilds propagate)
    CCamera & m_orthoCam;
    CCamera & m_perspCam;

    // The text test string changed every frame
    CSprite * m_pFrameCounter;
    uint m_frameCount;
};

#endif  // __run_state_h__

