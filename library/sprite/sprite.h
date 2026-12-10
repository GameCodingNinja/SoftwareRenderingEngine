
//
//  FILE:  sprite.h
//  DESC:  Sprite class
//

#ifndef __sprite_h__
#define __sprite_h__

// Physical component dependency
#include <common/object.h>

// Game lib dependencies
#include <objectdata/iobjectdata.h>
#include <common/size.h>

// Standard lib dependencies
#include <memory>
#include <vector>

// Forward declaration(s)
class CMatrix;
class CCamera;
class CLight;
class iVisualComponent;
class CVisualComponentFont;
class CFontProperties;
struct XMLNode;

class CSprite : public CObject
{
public:

    // Constructor
    CSprite( const iObjectData & objectData );

    // Destructor
    virtual ~CSprite();

    CSprite(const CSprite&) = delete;
    CSprite& operator=(const CSprite&) = delete;

    // Get the object data
    const iObjectData & GetObjectData() const;

    // Get the visual component
    iVisualComponent * GetVisualComponent();

    // Update the sprite 
    void Update();

    // Set the active lights
    void setLights( const std::vector<CLight> & lights );

    // Set the frame: a sprite sheet glyph, otherwise a texture
    void setFrame( uint index );

    // do the render
    void render( const CCamera & camera );

    // Font sprites only (genType font). These throw for other sprites.
    // Load the font properties and optional fontString from a node's <font> child
    void loadFontPropFromNode( const XMLNode & node );

    // Set the font properties. The next createFontString() rebuilds.
    void setFontProperties( const CFontProperties & fontProp );

    // Build the string's mesh. Does nothing when nothing changed. A '\n' starts a new line.
    void createFontString( const std::string & fontString );

    // Get the displayed string and its size
    const std::string & getFontString() const;
    const CSize<float> & getFontSize() const;

private:

    // Get the font component. Throws if this isn't a font sprite.
    CVisualComponentFont & getFontComponent() const;

    // The object data
    const iObjectData & m_objectData;

    // The visual part of the sprite
    std::unique_ptr<iVisualComponent> m_upVisualComponent;

    // The visual component when this is a font sprite, otherwise null
    CVisualComponentFont * m_pFontComponent;

    // The projection matrix
    const CMatrix m_projectionMatrix;

};

#endif
