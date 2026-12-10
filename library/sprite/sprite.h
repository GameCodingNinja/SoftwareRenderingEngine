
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
#include <common/color.h>
#include <script/scriptcomponent.h>
#include <script/scripttable.h>

// Standard lib dependencies
#include <memory>
#include <vector>
#include <span>
#include <string_view>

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

    // Run the sprite's active scripts
    void Update();

    // Set the active lights
    void setLights( const std::vector<CLight> & lights );

    // Set the frame: a sprite sheet glyph, otherwise a texture
    void setFrame( uint index );

    // Get the frame count and the current frame
    uint getFrameCount() const;
    uint getCurrentFrame() const;

    // Set/Get the color
    void setColor( const CColor<float> & color );
    void setColor( float r, float g, float b, float a );
    const CColor<float> & getColor() const;

    // Set the color back to the object data's color, or get that color
    void setDefaultColor();
    const CColor<float> & getDefaultColor() const;

    // Set/Get the alpha. A value over 1.5 is 0-255. The alpha stops at the
    // object data's alpha unless allowToExceed.
    void setAlpha( float alpha, bool allowToExceed = false );
    float getAlpha() const;

    // Set the alpha back to the object data's alpha, or get that alpha
    void setDefaultAlpha();
    float getDefaultAlpha() const;

    // Load the scripts of a node's <scriptList>. Fixed keys take the index of
    // their position, for prepare( index ). The default group is the object data's.
    void loadScriptFromNode( const XMLNode & node, std::span<const std::string_view> fixedKeys = {} );

    // Prepare the scripts flagged prepareOnInit
    void prepareOnInit();

    // Prepare a script by index or key. Returns false when there's no script.
    bool prepare( size_t index );
    bool prepare( std::string_view key );

    // Stop a script if it's running and recycle it, or also restart it
    bool stopAndRecycle( std::string_view key );
    bool stopAndRestart( std::string_view key );

    // Stop all the scripts and recycle them
    void resetAndRecycle();

    // do the render
    void render( const CCamera & camera );

    // Is this a font sprite (genType font)
    bool isFontSprite() const;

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

    // The scripts and their running contexts
    CScriptTable m_scriptTable;
    CScriptComponent m_scriptComponent;

    // The current frame
    uint m_frameIndex;

    // The projection matrix
    const CMatrix m_projectionMatrix;

};

#endif
