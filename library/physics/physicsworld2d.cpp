
//
//  FILE:  physicsworld2d.cpp
//  DESC:  Wrapper class for a Box2D world
//

// Physical component dependency
#include <physics/physicsworld2d.h>

// Game lib dependencies
#include <physics/physicscomponent2d.h>

#include <utilities/xmlParser.h>
#include <utilities/xmlparsehelper.h>
#include <utilities/exceptionhandling.h>
#include <utilities/highresolutiontimer.h>
#include <utilities/threadpool.h>
#include <utilities/genfunc.h>

// Box2D lib dependencies
#include <box2d/box2d.h>

// Standard lib dependencies
#include <algorithm>
#include <cfloat>
#include <climits>

//
//  DESC: Constructor
//
CPhysicsWorld2D::CPhysicsWorld2D() :
    m_worldId( b2_nullWorldId ),
    m_active( false ),
    m_timer( 0 ),
    m_stepTime( 0 ),
    m_stepTimeSec( 0 ),
    m_timeRatio( 0 ),
    m_subStepCount( 4 ),
    m_stepCount( 0 ),
    m_pixelsPerMeter( 0 ),
    m_taskCount( 0 )
{
    setFPS( 60 );
}


//
//  DESC: Destructor
//
CPhysicsWorld2D::~CPhysicsWorld2D()
{
    if( b2World_IsValid( m_worldId ) )
        b2DestroyWorld( m_worldId );
}


//
//  DESC: Create the Box2D world from the world's <physics2d> XML
//  PARAM: const XMLNode & xmlNode - the <physics2d> node
//         const std::string & context - names the world in the load errors
//
void CPhysicsWorld2D::loadFromXML( const XMLNode & xmlNode, const std::string & context )
{
    NParseHelper::checkAttributes( xmlNode, {}, context );
    NParseHelper::checkChildren( xmlNode, {"settings", "gravity", "stepping", "conversion"}, context );

    b2WorldDef worldDef = b2DefaultWorldDef();
    worldDef.gravity = { 0, 0 };

    // A threaded world splits its solver across the thread pool. Small worlds
    // step faster serially, so serial is the default.
    bool threaded = false;

    const XMLNode settingsXMLNode = xmlNode.getChildNode( "settings" );
    if( !settingsXMLNode.isEmpty() )
    {
        NParseHelper::checkAttributes( settingsXMLNode, {"active", "threaded"}, context );
        m_active = NParseHelper::loadBool( settingsXMLNode, "active", m_active, context );
        threaded = NParseHelper::loadBool( settingsXMLNode, "threaded", threaded, context );
    }

    // Gravity is in meters per second squared, Y up
    const XMLNode gravityXMLNode = xmlNode.getChildNode( "gravity" );
    if( !gravityXMLNode.isEmpty() )
    {
        NParseHelper::checkAttributes( gravityXMLNode, {"x", "y"}, context );
        worldDef.gravity.x = NParseHelper::loadFloat( gravityXMLNode, "x", 0, -FLT_MAX, FLT_MAX, context );
        worldDef.gravity.y = NParseHelper::loadFloat( gravityXMLNode, "y", 0, -FLT_MAX, FLT_MAX, context );
    }

    // The velocity and position iterations of Box2D 2.x map to one sub step count:
    // the usual 6 and 2 give Box2D's default of 4
    const XMLNode steppingXMLNode = xmlNode.getChildNode( "stepping" );
    if( !steppingXMLNode.isEmpty() )
    {
        NParseHelper::checkAttributes( steppingXMLNode, {"velocity", "position", "fps"}, context );
        const int velocity = NParseHelper::loadInt( steppingXMLNode, "velocity", 6, 1, INT_MAX, context );
        const int position = NParseHelper::loadInt( steppingXMLNode, "position", 2, 1, INT_MAX, context );
        m_subStepCount = std::max( 1, (velocity + position) / 2 );

        const float fps = NParseHelper::loadFloat( steppingXMLNode, "fps", 60, -FLT_MAX, FLT_MAX, context );
        if( !(fps > 1) )
        {
            throw NExcept::CCriticalException( "Physics Load Error!",
                NGenFunc::FormatString( "<stepping fps=\"%f\"> must be above 1 (%s).\n\n%s\nLine: %d",
                    fps, context, __FUNCTION__, __LINE__ ) );
        }

        setFPS( fps );
    }

    // Box2D works in meters
    const XMLNode conversionXMLNode = xmlNode.getChildNode( "conversion" );
    if( !conversionXMLNode.isEmpty() )
    {
        NParseHelper::checkAttributes( conversionXMLNode, {"pixelsPerMeter"}, context );
        m_pixelsPerMeter = NParseHelper::loadFloat( conversionXMLNode, "pixelsPerMeter", 0, 0, FLT_MAX, context );
    }

    if( !(m_pixelsPerMeter > 0) )
    {
        throw NExcept::CCriticalException( "Physics Load Error!",
            NGenFunc::FormatString( "A physics world needs <conversion pixelsPerMeter> above 0 (%s).\n\n%s\nLine: %d",
                context, __FUNCTION__, __LINE__ ) );
    }

    // Split the solver across the thread pool. The step runs in the update,
    // before rendering uses the pool. Box2D runs serially on the calling (main)
    // thread when the world isn't threaded or the pool has fewer than 2 threads.
    const int threadCount = static_cast<int>(CThreadPool::Instance().threadCount());
    if( threaded && (threadCount > 1) )
    {
        worldDef.workerCount = std::min( threadCount, B2_MAX_WORKERS );
        worldDef.enqueueTask = &CPhysicsWorld2D::EnqueueTask;
        worldDef.finishTask = &CPhysicsWorld2D::FinishTask;
        worldDef.userTaskContext = this;
    }

    m_worldId = b2CreateWorld( &worldDef );
}


//
//  DESC: Get the Box2D world
//
b2WorldId CPhysicsWorld2D::getWorldId() const
{
    return m_worldId;
}


//
//  DESC: Run one step for every step time that passed, at most
//        MAX_STEPS_PER_FRAME
//
void CPhysicsWorld2D::fixedTimeStep()
{
    if( m_active )
    {
        m_timer += CHighResTimer::Instance().GetElapsedTime();

        int steps = 0;
        while( (m_timer >= m_stepTime) && (steps < MAX_STEPS_PER_FRAME) )
        {
            step( m_stepTimeSec );
            m_timer -= m_stepTime;
            ++steps;
        }

        // Too far behind: drop the rest instead of catching up over the next frames
        if( m_timer >= m_stepTime )
            m_timer = 0;

        m_timeRatio = static_cast<float>(m_timer / m_stepTime);
    }
}


//
//  DESC: Run one step of the frame's time
//
void CPhysicsWorld2D::variableTimeStep()
{
    if( m_active )
    {
        step( static_cast<float>(CHighResTimer::Instance().GetElapsedTime() / 1000.0) );
        m_timeRatio = 1;
    }
}


//
//  DESC: Run one Box2D step
//
void CPhysicsWorld2D::step( float seconds )
{
    m_taskCount = 0;
    b2World_Step( m_worldId, seconds, m_subStepCount );
    ++m_stepCount;

    // Every body's user data is its physics component
    const b2BodyEvents events = b2World_GetBodyEvents( m_worldId );
    for( int i = 0; i < events.moveCount; ++i )
    {
        const b2BodyMoveEvent & event = events.moveEvents[i];
        static_cast<CPhysicsComponent2D *>(event.userData)->onStep( event.transform, m_stepCount );
    }
}


//
//  DESC: Set the steps per second of the fixed step
//
void CPhysicsWorld2D::setFPS( float fps )
{
    if( fps > 1 )
    {
        m_stepTimeSec = 1.f / fps;
        m_stepTime = m_stepTimeSec * 1000.0;

        // The next fixedTimeStep() steps
        m_timer = m_stepTime;
    }
}


//
//  DESC: Get the fraction of a fixed step left over, 0 to 1
//
float CPhysicsWorld2D::getTimeRatio() const
{
    return m_timeRatio;
}


//
//  DESC: Set-Get the activity of the world
//
void CPhysicsWorld2D::setActive( bool value )
{
    m_active = value;
}

bool CPhysicsWorld2D::isActive() const
{
    return m_active;
}


//
//  DESC: Get the pixels per meter
//
float CPhysicsWorld2D::getPixelsPerMeter() const
{
    return m_pixelsPerMeter;
}


//
//  DESC: Get the Box2D sub step count
//
int CPhysicsWorld2D::getSubStepCount() const
{
    return m_subStepCount;
}


//
//  DESC: Get the number of steps run
//
uint32_t CPhysicsWorld2D::getStepCount() const
{
    return m_stepCount;
}


//
//  DESC: Run a Box2D task on the thread pool
//  PARAM: pTask - the Box2D task
//         pTaskContext - its context
//         pUserContext - the world
//  RET: void * - the task's future, or null when it ran here
//
void * CPhysicsWorld2D::EnqueueTask( void ( *pTask )( void * ), void * pTaskContext, void * pUserContext )
{
    CPhysicsWorld2D * pWorld = static_cast<CPhysicsWorld2D *>(pUserContext);
    void * pUserTask = nullptr;

    if( pWorld->m_taskCount < B2_MAX_TASKS )
    {
        std::future<void> & task = pWorld->m_taskArray[pWorld->m_taskCount++];
        task = CThreadPool::Instance().post( pTask, pTaskContext );
        pUserTask = &task;
    }
    else
    {
        pTask( pTaskContext );
    }

    return pUserTask;
}


//
//  DESC: Wait for a Box2D task on the thread pool
//
void CPhysicsWorld2D::FinishTask( void * pUserTask, void * /*pUserContext*/ )
{
    static_cast<std::future<void> *>(pUserTask)->get();
}
