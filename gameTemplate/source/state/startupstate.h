
//
//  FILE:  startupstate.h
//  DESC:  CStartUp Class State. Shows the startup screen
//         while the rest of the assets load on a thread.
//

#ifndef __start_up_state_h__
#define __start_up_state_h__

// Physical component dependency
#include "igamestate.h"

// Game lib dependencies
#include <sprite/sprite.h>
#include <gui/uiprogressbar.h>
#include <common/camera.h>

// Standard lib dependencies
#include <memory>
#include <string>
#include <thread>
#include <atomic>

class CStartUpState : public iGameState
{
public:

    // Constructor
    CStartUpState();

    // Destructor
    virtual ~CStartUpState();

    // Load and show the startup screen, then start the load thread
    void Init() override;

    // Handle events
    void HandleEvent( const CEvent & rEvent ) override;

    // Set the loading bar from the load thread's progress
    void Update() override;

    // Transform the game objects
    void Transform() override;

    // 2D/3D Render of game content
    void render() override;

    // Is the state done
    bool DoStateChange() override;

private:

    // Load the assets on the load thread
    void AssetLoad();

private:

    // Startup screen logo. Created after the startup group loads.
    std::unique_ptr<CSprite> m_upLogo;

    // Camera (reference to a managed camera so projection rebuilds propagate)
    CCamera & m_orthoCam;

    // Loading bar under the logo
    std::unique_ptr<CUIProgressBar> m_upLoadBar;

    // Load steps the load thread has finished. The only value that crosses threads.
    std::atomic<int> m_loadStep;

    // Error messages caught on the load thread, rethrown on the main thread
    std::string m_errorTitle;
    std::string m_errorMsg;

    // Flag to indicate the state is done
    bool m_changeState;

    // Is the (startup) object data group loaded?
    bool m_startupLoaded;

    // Load thread. Declared last so it's joined before the other members are destroyed.
    std::jthread m_loadThread;
};

#endif  // __start_up_state_h__
