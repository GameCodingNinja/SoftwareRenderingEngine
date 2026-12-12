
//
//  FILE:  scriptstrategy.cpp
//  DESC:  CNode, CStrategy, and CStrategyMgr AngelScript registration,
//         with the Vulkan engine's names. Only object behavior: scripts
//         spawn, find, activate, and remove nodes and strategies; the
//         game's C++ loads, updates, and draws them. Calls that can find
//         nothing return a handle (CNode@) that may be null. A bad name
//         throws, which becomes a script exception naming it.
//  NOTE:  Handles aren't counted. A script must not keep a node's handle
//         after destroying it, or a strategy's after deleting it.
//

// Physical component dependency
#include <script/scriptstrategy.h>

// Game lib dependencies
#include <strategy/strategymanager.h>
#include <strategy/strategy.h>
#include <node/compositenode.h>
#include <sprite/sprite.h>
#include <script/scriptmanager.h>
#include <script/scriptglobals.h>
#include <script/scriptobject.h>
#include <utilities/genfunc.h>

// AngelScript lib dependencies
#include <angelscript.h>
#include <autowrapper/aswrappedcall.h>

namespace NScriptStrategy
{
    //
    //  DESC: Wrappers
    //
    int GetType( CNode & node )                                     { return (int)node.getType(); }
    CNode * FindChild( const std::string & name, CNode & node )    { return node.findChild( NGenFunc::CalcCRC16( name ) ); }
    CNode * GetObjectNode( CObject & object )                       { return object.getNode(); }

    // Every node in a strategy's tree is a CCompositeNode
    CNode * Create( const std::string & dataName, const std::string & instanceName, bool active, const std::string & group, CStrategy & strategy )
    { return strategy.create( dataName, instanceName, active, group ); }

    void Destroy( CNode * pNode, CStrategy & strategy )             { strategy.destroy( static_cast<CCompositeNode *>(pNode) ); }
    CNode * ActivateNode( const std::string & name, CStrategy & strategy ) { return strategy.activateNode( name ); }
    CNode * GetNode( const std::string & name, CStrategy & strategy ) { return strategy.getNode( name ); }

    //
    //  DESC: Register the classes with AngelScript. Register CSprite,
    //        CObject, and uiControl first.
    //
    void Register()
    {
        using namespace NScriptGlobals; // Used for Throw

        asIScriptEngine * pEngine = CScriptMgr::Instance().getEnginePtr();

        // Node types, for getType()
        Throw( pEngine->RegisterEnum( "ENodeType" ) );
        Throw( pEngine->RegisterEnumValue( "ENodeType", "OBJECT",     (int)ENodeType::OBJECT ) );
        Throw( pEngine->RegisterEnumValue( "ENodeType", "SPRITE",     (int)ENodeType::SPRITE ) );
        Throw( pEngine->RegisterEnumValue( "ENodeType", "UI_CONTROL", (int)ENodeType::UI_CONTROL ) );

        // A node in a strategy's tree
        Throw( pEngine->RegisterObjectType( "CNode", 0, asOBJ_REF|asOBJ_NOCOUNT) );

        Throw( pEngine->RegisterObjectMethod("CNode", "CSprite @ getSprite()",              WRAP_MFN(CNode, getSprite),  asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CNode", "CObject & getObject()",              WRAP_MFN(CNode, getObject),  asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CNode", "uiControl @ getControl()",           WRAP_MFN(CNode, getControl), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CNode", "ENodeType getType()",                WRAP_OBJ_LAST(GetType),      asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CNode", "int getId() const",                  WRAP_MFN(CNode, getId),      asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CNode", "CNode @ getParent()",                WRAP_MFN(CNode, getParent),  asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CNode", "CNode @ findChild(const string &in)", WRAP_OBJ_LAST(FindChild),   asCALL_GENERIC) );

        // The payload's node, null when the object isn't in a node
        Throw( pEngine->RegisterObjectMethod("CSprite", "CNode @ getNode()", WRAP_OBJ_LAST(GetObjectNode), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CObject", "CNode @ getNode()", WRAP_OBJ_LAST(GetObjectNode), asCALL_GENERIC) );

        // A strategy, with the CObject transform calls that move all its nodes
        Throw( pEngine->RegisterObjectType( "CStrategy", 0, asOBJ_REF|asOBJ_NOCOUNT) );
        NScriptObject::Register( pEngine, "CStrategy" );

        Throw( pEngine->RegisterObjectMethod("CStrategy", "CNode @ create(const string &in, const string &in instance = '', bool active = true, const string &in group = '')", WRAP_OBJ_LAST(Create), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CStrategy", "void destroy(CNode @)",                    WRAP_OBJ_LAST(Destroy),                asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CStrategy", "CNode @ activateNode(const string &in)",   WRAP_OBJ_LAST(ActivateNode),           asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CStrategy", "void deactivateNode(const string &in)",    WRAP_MFN(CStrategy, deactivateNode),   asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CStrategy", "CNode @ getNode(const string &in)",        WRAP_OBJ_LAST(GetNode),                asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CStrategy", "void setCamera(const string &in)",         WRAP_MFN(CStrategy, setCamera),        asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CStrategy", "void clear()",                             WRAP_MFN(CStrategy, clear),            asCALL_GENERIC) );

        // The strategy manager as the StrategyMgr global
        Throw( pEngine->RegisterObjectType( "CStrategyMgr", 0, asOBJ_REF|asOBJ_NOCOUNT) );

        Throw( pEngine->RegisterObjectMethod("CStrategyMgr", "CStrategy & getStrategy(const string &in)",      WRAP_MFN(CStrategyMgr, getStrategy),        asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CStrategyMgr", "CStrategy & activateStrategy(const string &in)", WRAP_MFN(CStrategyMgr, activateStrategy),   asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CStrategyMgr", "void deactivateStrategy(const string &in)",      WRAP_MFN(CStrategyMgr, deactivateStrategy), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CStrategyMgr", "void deleteStrategy(const string &in)",          WRAP_MFN(CStrategyMgr, deleteStrategy),     asCALL_GENERIC) );

        Throw( pEngine->RegisterGlobalProperty("CStrategyMgr StrategyMgr", &CStrategyMgr::Instance()) );
    }
}
