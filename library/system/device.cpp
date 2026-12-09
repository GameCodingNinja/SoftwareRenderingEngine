
//
//  FILE:  device.cpp
//  DESC:  Class used for window management
//

// Physical component dependency
#include <system/device.h>

// Game lib dependencies
#include <utilities/exceptionhandling.h>
#include <utilities/settings.h>
#include <utilities/genfunc.h>
#include <common/size.h>
#include <softwareRender/softwareRender.h>
#include <managers/cameramanager.h>
#include <system/windowfactory.h>
#include <system/iwindow.h>
#include <system/iframebuffer.h>

//
//  DESC: Constructer
//
CDevice::CDevice()
{
}

//
//  DESC: destructer
//
CDevice::~CDevice()
{
}

//
//  DESC: Create the window
//
void CDevice::Create()
{
    // Get the window size
    const CSize<int> size( CSettings::Instance().getSize() );

    // Create the native window
    m_upWindow = CreateNativeWindow();
    m_upWindow->Create( size.getW(), size.getH() );

    // Set the software render surface to the window's framebuffer
    CSoftwareRender::Instance().setSurface( m_upWindow->GetFrameBuffer() );

    // Set the full screen
    if( CSettings::Instance().getFullScreen() )
        SetFullScreen( CSettings::Instance().getFullScreen() );
}


//
//  DESC: Show/Hide the Window
//
void CDevice::ShowWindow( bool visible )
{
    m_upWindow->Show( visible );
}

//
//  DESC: Set full screen or windowed mode
//
void CDevice::SetFullScreen( bool fullscreen )
{
    m_upWindow->SetFullScreen( fullscreen );

    NGenFunc::PostDebugMsg( "SetFullScreen called" );
}

//
//  DESC: Handle the resolution change
//
void CDevice::HandleResolutionChange( int width, int height )
{
    // Resize the framebuffer to the new dimensions
    m_upWindow->GetFrameBuffer()->Resize( width, height );

    // Update the settings with the new size and recalculate ratios
    CSettings::Instance().setSize( CSize<float>(width, height) );
    CSettings::Instance().calcRatio();

    // Set the software render surface to the resized framebuffer
    CSoftwareRender::Instance().setSurface( m_upWindow->GetFrameBuffer() );

    // Rebuild all camera projection matrixes
    CCameraMgr::Instance().rebuildProjectionMatrix();
}

//
//  DESC: Get the native window
//
IWindow * CDevice::GetNativeWindow()
{
    return m_upWindow.get();
}

//
//  DESC: Get the frame buffer
//
IFrameBuffer * CDevice::GetFrameBuffer()
{
    return m_upWindow->GetFrameBuffer();
}
