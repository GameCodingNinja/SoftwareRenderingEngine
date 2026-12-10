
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

    // Transform the game objects
    void Transform();

    // Update objects that require them
    void Update();

    // 2D/3D Render of game content
    void render();

private:

    // Add a GUI test sprite from the (menu) or (run) group
    CSprite & addSprite( std::deque<CSprite> & spriteDeq, const std::string & group, const std::string & name, const CPoint<float> & pos );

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

    // Cameras (references to managed cameras so projection rebuilds propagate)
    CCamera & m_orthoCam;
    CCamera & m_perspCam;
};

#endif  // __run_state_h__

