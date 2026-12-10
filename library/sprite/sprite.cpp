
//
//  FILE:  sprite.cpp
//  DESC:  Sprite class
//

// Physical component dependency
#include <sprite/sprite.h>

// Game lib dependencies
#include <objectdata/iobjectdata.h>
#include <objectdata/objectdata2d.h>
#include <objectdata/objectdata3d.h>
#include <2d/visualcomponent2d.h>
#include <2d/visualcomponentfont.h>
#include <3d/visualcomponent3d.h>
#include <common/camera.h>
#include <common/light.h>
#include <utilities/exceptionhandling.h>
#include <utilities/genfunc.h>

//
//  DESC: Constructer
//
CSprite::CSprite( const iObjectData & objectData )
    : m_objectData( objectData ),
      m_pFontComponent( nullptr )
{
    if( objectData.Is2D() )
    {
        const CObjectData2D & objectData2D = static_cast<const CObjectData2D &>(objectData);

        if( objectData2D.IsGenTypeFont() )
        {
            m_pFontComponent = new CVisualComponentFont( objectData2D );
            m_upVisualComponent.reset( m_pFontComponent );
        }
        else
        {
            m_upVisualComponent.reset( new CVisualComponent2d( objectData2D ) );
        }

        // Start with the object data's scale
        setScale( objectData2D.GetScale() );
    }
    else if( objectData.Is3D() )
    {
        m_upVisualComponent.reset( new CVisualComponent3d( static_cast<const CObjectData3D &>(objectData) ) );
    }
}

//
//  DESC: destructer
//
CSprite::~CSprite()
{
}

//
//  DESC: Update the sprite
//
void CSprite::Update()
{
}

//
//  DESC: Set the active lights
//
void CSprite::setLights( const std::vector<CLight> & lights )
{
    m_upVisualComponent.get()->setLights( lights );
}

//
//  DESC: Set the frame: a sprite sheet glyph, otherwise a texture
//
void CSprite::setFrame( uint index )
{
    m_upVisualComponent->setFrame( index );
}

//
//  DESC: do the render
//
void CSprite::render( const CCamera & camera )
{
    if( isVisible() )
        m_upVisualComponent->render( m_matrix, camera );

}

//
//  DESC: Get the visual component
//
iVisualComponent * CSprite::GetVisualComponent()
{
    return m_upVisualComponent.get();

}

//
//  DESC: Get the object data
//
const iObjectData & CSprite::GetObjectData() const
{
    return m_objectData;

}

//
//  DESC: Get the font component. Throws if this isn't a font sprite.
//
CVisualComponentFont & CSprite::getFontComponent() const
{
    if( m_pFontComponent == nullptr )
    {
        throw NExcept::CCriticalException("Sprite Error!",
            NGenFunc::FormatString("Font call on a sprite that isn't a font.\n\n%s\nLine: %d", __FUNCTION__, __LINE__));
    }

    return *m_pFontComponent;
}

//
//  DESC: Load the font properties and optional fontString from a node's <font> child
//
void CSprite::loadFontPropFromNode( const XMLNode & node )
{
    getFontComponent().loadFontPropFromNode( node );
}

//
//  DESC: Set the font properties. The next createFontString() rebuilds.
//
void CSprite::setFontProperties( const CFontProperties & fontProp )
{
    getFontComponent().setFontProperties( fontProp );
}

//
//  DESC: Build the string's mesh. Does nothing when nothing changed.
//
void CSprite::createFontString( const std::string & fontString )
{
    getFontComponent().createFontString( fontString );
}

//
//  DESC: Get the displayed string and its size
//
const std::string & CSprite::getFontString() const
{
    return getFontComponent().getFontString();
}

const CSize<float> & CSprite::getFontSize() const
{
    return getFontComponent().getFontSize();
}
