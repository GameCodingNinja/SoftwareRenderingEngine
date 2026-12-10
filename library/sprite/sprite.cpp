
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

// AngelScript lib dependencies
#include <angelscript.h>

//
//  DESC: Constructer
//
CSprite::CSprite( const iObjectData & objectData )
    : m_objectData( objectData ),
      m_pFontComponent( nullptr ),
      m_frameIndex( 0 )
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
//  DESC: Run the sprite's active scripts
//
void CSprite::Update()
{
    m_scriptComponent.update();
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
    m_frameIndex = index;
}


//
//  DESC: Is this a font sprite (genType font)
//
bool CSprite::isFontSprite() const
{
    return (m_pFontComponent != nullptr);
}


//
//  DESC: Get the frame count and the current frame
//
uint CSprite::getFrameCount() const
{
    return m_upVisualComponent->getFrameCount();
}

uint CSprite::getCurrentFrame() const
{
    return m_frameIndex;
}


//
//  DESC: Set/Get the color
//
void CSprite::setColor( const CColor<float> & color )
{
    m_upVisualComponent->setColor( color );
}

void CSprite::setColor( float r, float g, float b, float a )
{
    m_upVisualComponent->setColor( CColor<float>( r, g, b, a ) );
}

const CColor<float> & CSprite::getColor() const
{
    return m_upVisualComponent->getColor();
}


//
//  DESC: Set the color back to the object data's color, or get that color
//
void CSprite::setDefaultColor()
{
    m_upVisualComponent->setColor( m_upVisualComponent->getDefaultColor() );
}

const CColor<float> & CSprite::getDefaultColor() const
{
    return m_upVisualComponent->getDefaultColor();
}


//
//  DESC: Set/Get the alpha. A value over 1.5 is 0-255. The alpha stops
//        at the object data's alpha unless allowToExceed.
//
void CSprite::setAlpha( float alpha, bool allowToExceed )
{
    if( alpha > 1.5f )
        alpha *= defs_RGB_TO_DEC;

    const float defaultAlpha = getDefaultAlpha();
    if( !allowToExceed && (alpha > defaultAlpha) )
        alpha = defaultAlpha;

    CColor<float> color = m_upVisualComponent->getColor();
    color.a = alpha;
    m_upVisualComponent->setColor( color );
}

float CSprite::getAlpha() const
{
    return m_upVisualComponent->getColor().a;
}


//
//  DESC: Set the alpha back to the object data's alpha, or get that alpha
//
void CSprite::setDefaultAlpha()
{
    setAlpha( getDefaultAlpha() );
}

float CSprite::getDefaultAlpha() const
{
    return m_upVisualComponent->getDefaultColor().a;
}


//
//  DESC: Load the scripts of a node's <scriptList>
//
void CSprite::loadScriptFromNode( const XMLNode & node, std::span<const std::string_view> fixedKeys )
{
    m_scriptTable.loadFromNode(
        node,
        m_objectData.GetGroup(),
        NGenFunc::FormatString( "sprite %s, %s", m_objectData.GetName(), m_objectData.GetGroup() ),
        fixedKeys );
}


//
//  DESC: Prepare the scripts flagged prepareOnInit
//
void CSprite::prepareOnInit()
{
    for( size_t i = 0; i < m_scriptTable.size(); ++i )
    {
        if( m_scriptTable.get( i ).prepareOnInit )
            prepare( i );
    }
}


//
//  DESC: Prepare a script by index or key. Returns false when there's no script.
//
bool CSprite::prepare( size_t index )
{
    bool result = false;

    if( index < m_scriptTable.size() )
    {
        const CScriptTable::SScript & rScript = m_scriptTable.get( index );
        if( rScript.pFunc != nullptr )
        {
            const CScriptParam param( static_cast<void *>(this) );
            m_scriptComponent.prepare( rScript.pFunc, std::span( &param, 1 ) );

            // Run it once now; a script that doesn't suspend finishes here
            if( rScript.forceUpdate )
                m_scriptComponent.update( true );

            result = true;
        }
    }

    return result;
}

bool CSprite::prepare( std::string_view key )
{
    const int index = m_scriptTable.find( key );

    return (index >= 0) && prepare( (size_t)index );
}


//
//  DESC: Stop a script if it's running and recycle it, or also restart it
//
bool CSprite::stopAndRecycle( std::string_view key )
{
    bool result = false;

    const int index = m_scriptTable.find( key );
    if( (index >= 0) && (m_scriptTable.get( index ).pFunc != nullptr) )
    {
        m_scriptComponent.stopAndRecycle( m_scriptTable.get( index ).pFunc->GetName() );
        result = true;
    }

    return result;
}

bool CSprite::stopAndRestart( std::string_view key )
{
    return stopAndRecycle( key ) && prepare( key );
}


//
//  DESC: Stop all the scripts and recycle them
//
void CSprite::resetAndRecycle()
{
    m_scriptComponent.resetAndRecycle();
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
