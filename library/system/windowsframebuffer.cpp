
//
//  FILE:  windowsframebuffer.cpp
//  DESC:  Windows framebuffer implementation using CPU buffers
//         presented through a DXGI flip-model swap chain.
//

#ifdef _WIN32

// Physical component dependency
#include <system/windowsframebuffer.h>

// DirectX dependencies
#include <d3d11.h>
#include <dxgi1_2.h>

// Standard lib dependencies
#include <cstring>

// Game lib dependencies
#include <utilities/exceptionhandling.h>
#include <utilities/genfunc.h>

//
//  DESC: Format a failed HRESULT for an exception message
//
static std::string FormatHResult( HRESULT hr )
{
    return NGenFunc::FormatString( " (HRESULT 0x%08X)", static_cast<unsigned int>(hr) );
}


//
//  DESC: Constructor — creates the CPU buffers and the swap chain
//
CWindowsFrameBuffer::CWindowsFrameBuffer(HWND hWnd, int width, int height, bool vSync) :
    m_hWnd(hWnd),
    m_backIndex(0),
    m_width(width),
    m_height(height),
    m_vSync(vSync),
    m_pDevice(nullptr),
    m_pContext(nullptr),
    m_pSwapChain(nullptr),
    m_pBackBuffer(nullptr)
{
    const size_t pixelCount = static_cast<size_t>(m_width) * static_cast<size_t>(m_height);
    m_pixels[0].assign(pixelCount, 0);
    m_pixels[1].assign(pixelCount, 0);

    // Create the D3D11 device, falling back to WARP when no hardware device is available
    D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_0;
    HRESULT hr = D3D11CreateDevice(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION,
        &m_pDevice, &featureLevel, &m_pContext);

    if( FAILED(hr) )
    {
        hr = D3D11CreateDevice(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
            nullptr, 0, D3D11_SDK_VERSION,
            &m_pDevice, &featureLevel, &m_pContext);
    }

    if( FAILED(hr) )
    {
        throw NExcept::CCriticalException("Windows Framebuffer Error!",
            "Failed to create D3D11 device." + FormatHResult(hr));
    }

    IDXGIDevice * pDXGIDevice = nullptr;
    IDXGIAdapter * pAdapter = nullptr;
    IDXGIFactory2 * pFactory = nullptr;

    hr = m_pDevice->QueryInterface(IID_PPV_ARGS(&pDXGIDevice));
    if( SUCCEEDED(hr) )
        hr = pDXGIDevice->GetAdapter(&pAdapter);
    if( SUCCEEDED(hr) )
        hr = pAdapter->GetParent(IID_PPV_ARGS(&pFactory));

    if( SUCCEEDED(hr) )
    {
        // Create a flip-model swap chain for the window
        DXGI_SWAP_CHAIN_DESC1 swapChainDesc;
        std::memset(&swapChainDesc, 0, sizeof(swapChainDesc));
        swapChainDesc.Width = static_cast<UINT>(m_width);
        swapChainDesc.Height = static_cast<UINT>(m_height);
        swapChainDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        swapChainDesc.SampleDesc.Count = 1;
        swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        swapChainDesc.BufferCount = 2;
        swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
        swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;

        hr = pFactory->CreateSwapChainForHwnd(
            m_pDevice, m_hWnd, &swapChainDesc, nullptr, nullptr, &m_pSwapChain);

        // Let the game manage full-screen mode instead of DXGI's Alt+Enter
        if( SUCCEEDED(hr) )
            pFactory->MakeWindowAssociation(m_hWnd, DXGI_MWA_NO_ALT_ENTER);
    }

    if( pFactory != nullptr )
        pFactory->Release();
    if( pAdapter != nullptr )
        pAdapter->Release();
    if( pDXGIDevice != nullptr )
        pDXGIDevice->Release();

    if( FAILED(hr) || (m_pSwapChain == nullptr) )
    {
        ReleaseDevice();
        throw NExcept::CCriticalException("Windows Framebuffer Error!",
            "Failed to create swap chain." + FormatHResult(hr));
    }

    try
    {
        CreateBackBuffer();
    }
    catch( ... )
    {
        ReleaseDevice();
        throw;
    }
}


//
//  DESC: Destructor
//
CWindowsFrameBuffer::~CWindowsFrameBuffer()
{
    ReleaseDevice();

}


//
//  DESC: Get the raw pixel buffer (returns the back buffer)
//
uint32_t* CWindowsFrameBuffer::getPixels()
{
    return m_pixels[m_backIndex].data();

}


//
//  DESC: Get framebuffer width
//
int CWindowsFrameBuffer::getWidth() const
{
    return m_width;

}


//
//  DESC: Get framebuffer height
//
int CWindowsFrameBuffer::getHeight() const
{
    return m_height;

}


//
//  DESC: Clear the pixel buffer to zero (black)
//
void CWindowsFrameBuffer::Clear()
{
    std::memset(m_pixels[m_backIndex].data(), 0, m_pixels[m_backIndex].size() * sizeof(uint32_t));

}


//
//  DESC: Get the swap chain's back buffer texture
//
void CWindowsFrameBuffer::CreateBackBuffer()
{
    HRESULT hr = m_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&m_pBackBuffer));
    if( FAILED(hr) || (m_pBackBuffer == nullptr) )
    {
        throw NExcept::CCriticalException("Windows Framebuffer Error!",
            "Failed to get swap chain back buffer." + FormatHResult(hr));
    }

}


//
//  DESC: Release the COM device and swap chain resources
//
void CWindowsFrameBuffer::ReleaseDevice()
{
    if( m_pBackBuffer != nullptr )
    {
        m_pBackBuffer->Release();
        m_pBackBuffer = nullptr;
    }

    if( m_pSwapChain != nullptr )
    {
        m_pSwapChain->Release();
        m_pSwapChain = nullptr;
    }

    if( m_pContext != nullptr )
    {
        m_pContext->Release();
        m_pContext = nullptr;
    }

    if( m_pDevice != nullptr )
    {
        m_pDevice->Release();
        m_pDevice = nullptr;
    }

}


//
//  DESC: Resize the framebuffer to new dimensions
//
void CWindowsFrameBuffer::Resize(int width, int height)
{
    // Early out if dimensions haven't changed
    if( width == m_width && height == m_height )
        return;

    // Release the old back buffer reference before resizing the swap chain
    if( m_pBackBuffer != nullptr )
    {
        m_pBackBuffer->Release();
        m_pBackBuffer = nullptr;
    }

    HRESULT hr = m_pSwapChain->ResizeBuffers(
        0, static_cast<UINT>(width), static_cast<UINT>(height),
        DXGI_FORMAT_UNKNOWN, 0);

    if( FAILED(hr) )
    {
        throw NExcept::CCriticalException("Windows Framebuffer Error!",
            "Failed to resize swap chain." + FormatHResult(hr));
    }

    // Update dimensions
    m_width = width;
    m_height = height;
    const size_t pixelCount = static_cast<size_t>(m_width) * static_cast<size_t>(m_height);
    m_pixels[0].assign(pixelCount, 0);
    m_pixels[1].assign(pixelCount, 0);

    // Reset back buffer index
    m_backIndex = 0;

    CreateBackBuffer();

}


//
//  DESC: Upload the back buffer and present it
//
void CWindowsFrameBuffer::Flip()
{
    m_pContext->UpdateSubresource(
        m_pBackBuffer, 0, nullptr,
        m_pixels[m_backIndex].data(),
        static_cast<UINT>(m_width * sizeof(uint32_t)), 0);

    HRESULT hr = m_pSwapChain->Present(m_vSync ? 1 : 0, 0);
    if( FAILED(hr) )
    {
        throw NExcept::CCriticalException("Windows Framebuffer Error!",
            "Failed to present swap chain." + FormatHResult(hr));
    }

    // Swap to the other buffer
    m_backIndex = 1 - m_backIndex;

}

#endif
