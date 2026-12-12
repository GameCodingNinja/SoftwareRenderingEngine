
//
//  FILE:  compositenode.cpp
//  DESC:  A node that groups CObjects, CSprites, and UI controls
//

// Physical component dependency
#include <node/compositenode.h>

// Game lib dependencies
#include <node/nodedata.h>
#include <node/nodedatalist.h>
#include <sprite/sprite.h>
#include <gui/uicontrol.h>
#include <common/camera.h>
#include <common/size.h>

// Standard lib dependencies
#include <cmath>

//
//  DESC: Constructor
//
CCompositeNode::CCompositeNode( uint8_t nodeId, uint8_t parentId ) :
    CNode( nodeId, parentId ),
    m_radius(0.f),
    m_headState(EHeadState::NONE),
    m_pInstanceName(nullptr)
{
}

//
//  DESC: Prepare every payload's prepareOnInit scripts and init the UI controls
//
void CCompositeNode::init()
{
    if( getType() == ENodeType::UI_CONTROL )
        getControl()->init();
    else
        getObject()->prepareOnInit();

    for( auto & child : getChildren() )
        static_cast<CCompositeNode &>(*child).init();
}

//
//  DESC: Run the payloads' scripts, each node before its children
//
void CCompositeNode::update()
{
    // A control also runs its sprites' scripts; a sprite's or object's are CObject's
    if( getType() == ENodeType::UI_CONTROL )
        getControl()->update();
    else
        getObject()->update();

    for( auto & child : getChildren() )
        static_cast<CCompositeNode &>(*child).update();
}

//
//  DESC: Transform a head node and its children
//
void CCompositeNode::transform()
{
    CObject * pObject = getObject();
    pObject->transform();

    for( auto & child : getChildren() )
        static_cast<CCompositeNode &>(*child).transform( *pObject );
}

//
//  DESC: Transform a node under a parent, and its children
//
void CCompositeNode::transform( const CObject & parent )
{
    CObject * pObject = getObject();
    pObject->transform( parent );

    for( auto & child : getChildren() )
        static_cast<CCompositeNode &>(*child).transform( *pObject );
}

//
//  DESC: Render the nodes. A hidden node skips its children.
//
void CCompositeNode::render( const CCamera & camera )
{
    if( getObject()->isVisible() )
    {
        if( getType() == ENodeType::SPRITE )
            getSprite()->render( camera );

        else if( getType() == ENodeType::UI_CONTROL )
            getControl()->render( camera );

        for( auto & child : getChildren() )
            static_cast<CCompositeNode &>(*child).render( camera );
    }
}

//
//  DESC: Calculate a head node's radius
//
void CCompositeNode::calcRadius( const CNodeDataList & dataList )
{
    CSize<float> size;

    // The head's own size already includes its scale
    growSize( dataList, size, 0.f, 0.f, 1.f, 1.f );

    const CPoint<float> & scale = getObject()->getScale();
    addChildSizes( dataList, size, 0.f, 0.f, scale.x, scale.y );

    m_radius = size.getLength() / 2.f;
}

//
//  DESC: Get the radius from calcRadius()
//
float CCompositeNode::getRadius() const
{
    return m_radius;
}

//
//  DESC: Add the children's sizes. x, y is this node's scaled offset from the
//        head node's center, and sx, sy is the product of the scales from the
//        head down to this node, which scales its children.
//
void CCompositeNode::addChildSizes( const CNodeDataList & dataList, CSize<float> & size, float x, float y, float sx, float sy )
{
    for( auto & child : getChildren() )
    {
        CCompositeNode & rChild = static_cast<CCompositeNode &>(*child);
        const CPoint<float> & pos = rChild.getObject()->getPos();
        const CPoint<float> & scale = rChild.getObject()->getScale();
        const float childX = x + (pos.x * sx);
        const float childY = y + (pos.y * sy);

        rChild.growSize( dataList, size, childX, childY, sx, sy );
        rChild.addChildSizes( dataList, size, childX, childY, sx * scale.x, sy * scale.y );
    }
}

//
//  DESC: Grow the size to hold this node's payload, placed x, y from the
//        head node's center. sx, sy is the product of its parents' scales;
//        the payload's size already includes its own scale.
//
void CCompositeNode::growSize( const CNodeDataList & dataList, CSize<float> & size, float x, float y, float sx, float sy )
{
    if( dataList.getData()[getNodeId()].useSizeForRadius() )
    {
        CSize<float> objSize;

        if( getType() == ENodeType::SPRITE )
        {
            objSize = getSprite()->getSize();
        }
        else if( getType() == ENodeType::UI_CONTROL )
        {
            const CUIControl * pControl = getControl();
            objSize = pControl->getSize();
            objSize.w *= pControl->getScale().x;
            objSize.h *= pControl->getScale().y;
        }

        // The payload reaches |x| + w/2 from the center, so the size that holds it is 2|x| + w
        const float w = (objSize.w * sx) + (2.f * std::fabs( x ));
        const float h = (objSize.h * sy) + (2.f * std::fabs( y ));

        if( w > size.w )
            size.w = w;

        if( h > size.h )
            size.h = h;
    }
}
