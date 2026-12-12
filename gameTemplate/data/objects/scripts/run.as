
//
//  FILE:  run.as
//  DESC:  Run state sprite scripts
//

//
//  DESC: Spin the 3D logo while the game runs
//  NOTE: The spin scripts wait a frame: the update that activates the
//        nodes runs behind the pause menu, and shouldn't turn them.
//
void Logo_Spin( CSprite & sprite )
{
    Suspend();

    while( true )
    {
        sprite.incRot( 0, 0.1 * HighResTimer.getElapsedTime(), 0 );
        Suspend();
    }
}

//
//  DESC: Spin the 3D cube while the game runs
//
void Cube_Spin( CSprite & sprite )
{
    Suspend();

    while( true )
    {
        float rot = 0.1 * HighResTimer.getElapsedTime();
        sprite.incRot( rot, rot, rot );
        Suspend();
    }
}
