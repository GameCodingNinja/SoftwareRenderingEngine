/************************************************************************
*    FILE NAME:       xmlparsehelper.cpp
*
*    DESCRIPTION:     General xml parse helper functions
************************************************************************/            

// Physical component dependency
#include <utilities/xmlparsehelper.h>

// Game lib dependencies
#include <utilities/exceptionhandling.h>
#include <utilities/genfunc.h>

// Standard lib dependencies
#include <cstring>
#include <cstdlib>

namespace NParseHelper
{
    /************************************************************************
    *    desc:  Load the 2d vertex
    *
    *    param: node - passed in node
    ************************************************************************/
    /*CVertex LoadVertex2d( const XMLNode & node )
    {
        CVertex vert2D;

        if( !node.isEmpty() )
        {
            if( node.isAttributeSet( "x" ) )
                vert2D.vert.x = std::atof( node.getAttribute( "x" ) );

            if( node.isAttributeSet( "y" ) )
                vert2D.vert.y = std::atof( node.getAttribute( "y" ) );

            if( node.isAttributeSet( "z" ) )
                vert2D.vert.z = std::atof( node.getAttribute( "z" ) );

            if( node.isAttributeSet( "u" ) )
                vert2D.uv.u = std::atof( node.getAttribute( "u" ) );

            if( node.isAttributeSet( "v" ) )
                vert2D.uv.v = std::atof( node.getAttribute( "v" ) );
        }

        return vert2D;

    }*/


    /************************************************************************
    *    desc:  Load the position
    *
    *    param: node - passed in node
    ************************************************************************/
    CPoint<float> loadPosition( const XMLNode & node, bool & loaded )
    {
        CPoint<float> point;

        loaded = false;

        XMLNode positionNode = node.getChildNode( "position" );

        if( !positionNode.isEmpty() )
        {
            loaded = true;

            if( positionNode.isAttributeSet( "x" ) )
                point.x = std::atof( positionNode.getAttribute( "x" ) );

            if( positionNode.isAttributeSet( "y" ) )
                point.y = std::atof( positionNode.getAttribute( "y" ) );

            if( positionNode.isAttributeSet( "z" ) )
                point.z = std::atof( positionNode.getAttribute( "z" ) );
        }

        return point;

    }

    CPoint<float> loadPosition( const XMLNode & node )
    {
        bool dummy;
        return loadPosition( node, dummy );
    }


    /************************************************************************
    *    desc:  Load the direction
    *
    *    param: node - passed in node
    ************************************************************************/
    CPoint<float> loadDirection( const XMLNode & node, bool & loaded )
    {
        CPoint<float> point;

        loaded = false;

        XMLNode directionNode = node.getChildNode( "direction" );

        if( !directionNode.isEmpty() )
        {
            loaded = true;

            if( directionNode.isAttributeSet( "x" ) )
                point.x = std::atof( directionNode.getAttribute( "x" ) );

            if( directionNode.isAttributeSet( "y" ) )
                point.y = std::atof( directionNode.getAttribute( "y" ) );

            if( directionNode.isAttributeSet( "z" ) )
                point.z = std::atof( directionNode.getAttribute( "z" ) );

            point.normalize();
        }

        return point;

    }

    CPoint<float> loadDirection( const XMLNode & node )
    {
        bool dummy;
        return loadDirection( node, dummy );
    }


    /************************************************************************
    *    desc:  Load the rotation
    *
    *    param: node - passed in node
    ************************************************************************/
    CPoint<float> loadRotation( const XMLNode & node, bool & loaded )
    {
        CPoint<float> point;

        loaded = false;

        XMLNode rotationNode = node.getChildNode( "rotation" );

        if( !rotationNode.isEmpty() )
        {
            loaded = true;

            if( rotationNode.isAttributeSet( "x" ) )
                point.x = std::atof( rotationNode.getAttribute( "x" ) );

            if( rotationNode.isAttributeSet( "y" ) )
                point.y = std::atof( rotationNode.getAttribute( "y" ) );

            if( rotationNode.isAttributeSet( "z" ) )
                point.z = std::atof( rotationNode.getAttribute( "z" ) );
        }

        return point;

    }

    CPoint<float> loadRotation( const XMLNode & node )
    {
        bool dummy;
        return loadRotation( node, dummy );
    }


    /************************************************************************
    *    desc:  Load the scale
    *
    *    param: node - passed in node
    ************************************************************************/
    CPoint<float> loadScale( const XMLNode & node, bool & loaded )
    {
        CPoint<float> point(1,1,1);

        loaded = false;

        XMLNode scaleNode = node.getChildNode( "scale" );
        if( !scaleNode.isEmpty() )
        {
            loaded = true;

            if( scaleNode.isAttributeSet( "uniform" ) )
                    point.set( std::atof( scaleNode.getAttribute( "uniform" ) ) );

            else
            {
                if( scaleNode.isAttributeSet( "x" ) )
                    point.x = std::atof( scaleNode.getAttribute( "x" ) );

                if( scaleNode.isAttributeSet( "y" ) )
                    point.y = std::atof( scaleNode.getAttribute( "y" ) );

                if( scaleNode.isAttributeSet( "z" ) )
                    point.z = std::atof( scaleNode.getAttribute( "z" ) );
            }
        }

        return point;

    }

    CPoint<float> loadScale( const XMLNode & node )
    {
        bool dummy;
        return loadScale( node, dummy );

    }


    /************************************************************************
    *    desc:  Load the color
    *
    *    param: node - passed in node
    ************************************************************************/
    CColor<float> loadColor( const XMLNode & node, const CColor<float> & currentColor )
    {
        CColor<float> color( currentColor );

        XMLNode colorNode = node.getChildNode( "color" );
        if( !colorNode.isEmpty() )
        {
            if( colorNode.isAttributeSet( "r" ) )
                color.r = std::atof(colorNode.getAttribute( "r" ));

            if( colorNode.isAttributeSet( "g" ) )
                color.g = std::atof(colorNode.getAttribute( "g" ));

            if( colorNode.isAttributeSet( "b" ) )
                color.b = std::atof(colorNode.getAttribute( "b" ));

            if( colorNode.isAttributeSet( "a" ) )
                color.a = std::atof(colorNode.getAttribute( "a" ));

            // Convert if in RGBA format
            color.convert();
        }

        return color;

    }


    /************************************************************************
    *    desc:  Load the size
    *
    *    param: node - passed in node
    ************************************************************************/
    CSize<int> loadSize( const XMLNode & node )
    {
        CSize<int> size;

        XMLNode sizeNode = node.getChildNode( "size" );
        if( sizeNode.isAttributeSet("width") )
            size.w = std::atoi(sizeNode.getAttribute( "width" ));

        if( sizeNode.isAttributeSet("height") )
            size.h = std::atoi(sizeNode.getAttribute( "height" ));

        return size;

    }


    /************************************************************************
    *    desc:  Load the rect
    *
    *    param: node - passed in node
    ************************************************************************/
    CRect<int> loadRect( const XMLNode & node )
    {
        CRect<int> rect;

        XMLNode sizeNode = node.getChildNode( "rect" );
        if( sizeNode.isAttributeSet("x1") )
            rect.x1 = std::atoi(sizeNode.getAttribute( "x1" ));

        if( sizeNode.isAttributeSet("y1") )
            rect.y1 = std::atoi(sizeNode.getAttribute( "y1" ));

        if( sizeNode.isAttributeSet("x2") )
            rect.x2 = std::atoi(sizeNode.getAttribute( "x2" ));

        if( sizeNode.isAttributeSet("y2") )
            rect.y2 = std::atoi(sizeNode.getAttribute( "y2" ));

        return rect;

    }


    /************************************************************************
    *    desc:  Load the rotation
    *
    *    param: node - passed in node
    ************************************************************************/
    /*pair<int,int> LoadDivisions( const XMLNode & node )
    {
        pair<int,int> divisions;

        if( node.isAttributeSet("rows") )
            divisions.first = std::atof(node.getAttribute( "rows" ));

        if( node.isAttributeSet("columns") )
            divisions.second = std::atof(node.getAttribute( "columns" ));

        return divisions;

    }*/


    /************************************************************************
    *    desc:  Load the horizontal alignment
    *
    *    param: node - passed in node
    *           horzAlignment - passed in default alignment
    ************************************************************************/
    NDefs::EHorzAlignment loadHorzAlignment( const XMLNode & node, NDefs::EHorzAlignment horzAlignment )
    {
        NDefs::EHorzAlignment horzAlign = horzAlignment;

        if( node.isAttributeSet( "horzAlign" ) )
        {
            std::string horzAlignStr = node.getAttribute( "horzAlign" );
            if( horzAlignStr == "left" )
                horzAlign = NDefs::EHA_HORZ_LEFT;

            else if( horzAlignStr == "center" )
                horzAlign = NDefs::EHA_HORZ_CENTER;

            else if( horzAlignStr == "right" )
                horzAlign = NDefs::EHA_HORZ_RIGHT;
        }

        return horzAlign;

    }


    /************************************************************************
    *    desc:  Load the vertical alignment
    *
    *    param: node - passed in node
    *           horzAlignment - passed in default alignment
    ************************************************************************/
    NDefs::EVertAlignment loadVertAlignment( const XMLNode & node, NDefs::EVertAlignment vertAlignment )
    {
        NDefs::EVertAlignment vertAlign = vertAlignment;

        if( node.isAttributeSet( "vertAlign" ) )
        {
            std::string vertAlignStr = node.getAttribute( "vertAlign" );
            if( vertAlignStr == "top" )
                vertAlign = NDefs::EVA_VERT_TOP;

            else if( vertAlignStr == "center" )
                vertAlign = NDefs::EVA_VERT_CENTER;

            else if( vertAlignStr == "bottom" )
                vertAlign = NDefs::EVA_VERT_BOTTOM;
        }

        return vertAlign;

    }


    /************************************************************************
    *    desc:  Load the dynamic offset
    *
    *    param: node - passed in node
    *           dynamicOffset - bitmask to set
    *           dynamicOffsetPt - point to set
    ************************************************************************/
    CDynamicOffset loadDynamicOffset( const XMLNode & node )
    {
        CDynamicOffset dynamicOffset;

        XMLNode dynamicOffsetNode = node.getChildNode( "dynamicOffset" );

        if( !dynamicOffsetNode.isEmpty() )
        {
            if( dynamicOffsetNode.isAttributeSet( "left" ) )
            {
                dynamicOffset.AndBitMask( CDynamicOffset::EDO_LEFT );
                dynamicOffset.SetX( std::atof( dynamicOffsetNode.getAttribute( "left" ) ) );
            }
            else if( dynamicOffsetNode.isAttributeSet( "right" ) )
            {
                dynamicOffset.AndBitMask( CDynamicOffset::EDO_RIGHT );
                dynamicOffset.SetX( std::atof( dynamicOffsetNode.getAttribute( "right" ) ) );
            }
            else if( dynamicOffsetNode.isAttributeSet( "horzCenter" ) )
            {
                dynamicOffset.AndBitMask( CDynamicOffset::EDO_HORZ_CENTER );
                dynamicOffset.SetX( std::atof( dynamicOffsetNode.getAttribute( "horzCenter" ) ) );
            }

            if( dynamicOffsetNode.isAttributeSet( "top" ) )
            {
                dynamicOffset.AndBitMask( CDynamicOffset::EDO_TOP );
                dynamicOffset.SetY( std::atof( dynamicOffsetNode.getAttribute( "top" ) ) );
            }

            else if( dynamicOffsetNode.isAttributeSet( "bottom" ) )
            {
                dynamicOffset.AndBitMask( CDynamicOffset::EDO_BOTTOM );
                dynamicOffset.SetY( std::atof( dynamicOffsetNode.getAttribute( "bottom" ) ) );
            }
            else if( dynamicOffsetNode.isAttributeSet( "vertCenter" ) )
            {
                dynamicOffset.AndBitMask( CDynamicOffset::EDO_VERT_CENTER );
                dynamicOffset.SetX( std::atof( dynamicOffsetNode.getAttribute( "vertCenter" ) ) );
            }
        }

        return dynamicOffset;

    }


    /************************************************************************
    *    desc:  Throw if the node has an attribute that is not in the
    *           allowed list
    ************************************************************************/
    void checkAttributes( const XMLNode & node, std::initializer_list<const char *> allowed, const std::string & context )
    {
        for( int i = 0; i < node.nAttribute(); ++i )
        {
            const char * name = node.getAttributeName( i );
            bool found = false;

            for( const char * allowedName : allowed )
            {
                if( std::strcmp( name, allowedName ) == 0 )
                    found = true;
            }

            if( !found )
            {
                throw NExcept::CCriticalException( "XML Parse Error!",
                    NGenFunc::FormatString( "Unknown attribute \"%s\" on <%s> (%s).\n\n%s\nLine: %d",
                        name, node.getName(), context, __FUNCTION__, __LINE__ ) );
            }
        }
    }


    /************************************************************************
    *    desc:  Load a "true"/"false" attribute, or the default when it
    *           is not set
    ************************************************************************/
    bool loadBool( const XMLNode & node, const char * name, bool defaultValue, const std::string & context )
    {
        bool value = defaultValue;

        if( node.isAttributeSet( name ) )
        {
            const char * str = node.getAttribute( name );

            if( std::strcmp( str, "true" ) == 0 )
            {
                value = true;
            }
            else if( std::strcmp( str, "false" ) == 0 )
            {
                value = false;
            }
            else
            {
                throw NExcept::CCriticalException( "XML Parse Error!",
                    NGenFunc::FormatString( "Attribute \"%s\" must be true or false, not \"%s\" (%s).\n\n%s\nLine: %d",
                        name, str, context, __FUNCTION__, __LINE__ ) );
            }
        }

        return value;
    }


    /************************************************************************
    *    desc:  Load a number within [minValue, maxValue], or the default
    *           when it is not set
    ************************************************************************/
    float loadFloat( const XMLNode & node, const char * name, float defaultValue, float minValue, float maxValue, const std::string & context )
    {
        float value = defaultValue;

        if( node.isAttributeSet( name ) )
        {
            const char * str = node.getAttribute( name );
            char * pEnd = nullptr;
            value = std::strtof( str, &pEnd );

            if( (pEnd == str) || (*pEnd != '\0') )
            {
                throw NExcept::CCriticalException( "XML Parse Error!",
                    NGenFunc::FormatString( "Attribute \"%s\" must be a number, not \"%s\" (%s).\n\n%s\nLine: %d",
                        name, str, context, __FUNCTION__, __LINE__ ) );
            }

            // Written so NaN fails too
            if( !((value >= minValue) && (value <= maxValue)) )
            {
                throw NExcept::CCriticalException( "XML Parse Error!",
                    NGenFunc::FormatString( "Attribute \"%s\" must be between %g and %g, not %s (%s).\n\n%s\nLine: %d",
                        name, minValue, maxValue, str, context, __FUNCTION__, __LINE__ ) );
            }
        }

        return value;
    }

}

