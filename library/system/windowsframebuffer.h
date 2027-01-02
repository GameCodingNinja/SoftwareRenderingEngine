
//
//  FILE:  windowsframebuffer.h
//  DESC:  Windows framebuffer implementation using CPU buffers
//         presented through a DXGI flip-model swap chain.
//

#ifndef __windowsframebuffer_h__
#define __windowsframebuffer_h__

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

// Standard lib dependencies
#include <cstdint>
#include <vector>

// Game lib dependencies
#include <system/iframebuffer.h>

// Forward declaration(s)
struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11Texture2D;
struct IDXGISwapChain1;

class CWindowsFrameBuffer : public IFrameBuffer
{
public:

    // Constructor
    CWindowsFrameBuffer(HWND hWnd, int width, int height, bool vSync);

    // Destructor
    ~CWindowsFrameBuffer();

    // Get the raw pixel buffer (returns the back buffer)
    uint32_t* getPixels() override;

    // Get framebuffer dimensions
    int getWidth() const override;
    int getHeight() const override;

    // Clear the pixel buffer to zero (black)
    void Clear() override;

    // Resize the framebuffer to new dimensions
    void Resize(int width, int height) override;

    // Present the back buffer to the window
    void Flip() override;

private:

    // Create the back buffer texture for the current swap chain
    void CreateBackBuffer();

    // Release the COM device/swap-chain resources
    void ReleaseDevice();

    // Window handle (not owned — the window class owns it)
    HWND m_hWnd;

    // CPU pixel buffers (double buffered)
    std::vector<uint32_t> m_pixels[2];

    // Which buffer the engine is drawing to (0 or 1)
    int m_backIndex;

    // Dimensions
    int m_width;
    int m_height;

    // VSync enabled flag
    bool m_vSync;

    // Present resources
    ID3D11Device * m_pDevice;
    ID3D11DeviceContext * m_pContext;
    IDXGISwapChain1 * m_pSwapChain;
    ID3D11Texture2D * m_pBackBuffer;
};

#endif

#endif
