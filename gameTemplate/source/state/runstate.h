
/************************************************************************
*    FILE NAME:       runstate.h
*
*    DESCRIPTION:     CRunState Class State. Runs the game for the
*                     rest of the session.
************************************************************************/

#ifndef __run_state_h__
#define __run_state_h__

// Physical component dependency
#include "igamestate.h"

// Game lib dependencies
#include <sprite/sprite.h>
#include <common/camera.h>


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

    // Run state sprites
    CSprite m_background;
    CSprite m_background2;
    CSprite m_background3;
    CSprite m_enemy;
    CSprite m_logo;
    CSprite m_cube;

    // Cameras (references to managed cameras so projection rebuilds propagate)
    CCamera & m_orthoCam;
    CCamera & m_perspCam;
};

#endif  // __run_state_h__

