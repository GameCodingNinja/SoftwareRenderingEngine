
/************************************************************************
*    FILE NAME:       test.as
*
*    DESCRIPTION:     Script test for the run state's test screen
************************************************************************/

/************************************************************************
*    DESC:  Fade out and in, then pulse brighter and darker
************************************************************************/
void Test_FadeAndColor( CSprite & sprite )
{
    CColor hiColor = sprite.getDefaultColor();
    hiColor.transformHSV( 0, 1, 1.6 );

    CColor lowColor = sprite.getDefaultColor();
    lowColor.transformHSV( 0, 1, 0.4 );

    while( true )
    {
        NSpriteUtils::AlphaTo( 750, 0.f, sprite );
        NSpriteUtils::AlphaTo( 750, 1.f, sprite );

        NSpriteUtils::ColorTo( 750, hiColor, sprite );
        NSpriteUtils::ColorTo( 750, lowColor, sprite );
        NSpriteUtils::ColorTo( 750, sprite.getDefaultColor(), sprite );
    }
}


/************************************************************************
*    DESC:  Cycle the hue
************************************************************************/
void Test_HueCycle( CSprite & sprite )
{
    float hue = 0;

    while( true )
    {
        hue += HighResTimer.getElapsedTime() * 0.2;

        CColor color = sprite.getDefaultColor();
        color.transformHSV( hue, 1, 1 );
        sprite.setColor( color );

        Suspend();
    }
}


/************************************************************************
*    DESC:  Set the label text and hide or show it once a second
************************************************************************/
void Test_LabelInit( CSprite & sprite )
{
    sprite.createFontString( "From script" );
}

void Test_Blink( CSprite & sprite )
{
    while( true )
    {
        Hold( 1000 );
        sprite.setVisible( !sprite.isVisible() );
    }
}
