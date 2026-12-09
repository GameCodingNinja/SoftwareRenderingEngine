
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
#include <3d/visualcomponent3d.h>
#include <common/camera.h>
#include <common/light.h>

//
//  DESC: Constructer
//
CSprite::CSprite( const iObjectData & objectData )
    : m_objectData( objectData )
{
    if( objectData.Is2D() )
    {
        m_upVisualComponent.reset( new CVisualComponent2d( static_cast<const CObjectData2D &>(objectData) ) );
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
