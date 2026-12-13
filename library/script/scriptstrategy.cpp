
//
//  FILE:  scriptstrategy.cpp
//  DESC:  CNode, CStrategy, and CStrategyMgr AngelScript registration,
//         with the Vulkan engine's names. Only object behavior: scripts
//         spawn, find, activate, and remove nodes and strategies; the
//         game's C++ loads, updates, and draws them. Calls that can find
//         nothing return a handle (CNode@) that may be null. A bad name
//         throws, which becomes a script exception naming it.
//  NOTE:  CNode handles are counted proxies (CScriptRef): a handle kept
//         after its node is destroyed throws when used. Strategy handles
//         aren't counted yet; a script must not keep one after deleting
//         the strategy.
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
#include <utilities/exceptionhandling.h>

// AngelScript lib dependencies
#include <angelscript.h>
#include <autowrapper/aswrappedcall.h>

namespace NScriptStrategy
{
    // Scripts hold a node's counted proxy, never the node
    using CNodeRef = CScriptRef<CNode>;

    //
    //  DESC: Get a handle's node. Throws once the node is freed.
    //  PARAM: CNodeRef & ref - the handle's proxy
    //  RET: CNode & - the node
    //
    CNode & Get( CNodeRef & ref )
    {
        if( ref.get() == nullptr )
            throw NExcept::CCriticalException( "Script Node Error!",
                "CNode handle used after its node was destroyed." );

        return *ref.get();
    }

    //
    //  DESC: Make a handle to return to a script. The script owns the reference.
    //  PARAM: CNode * pNode - the node, or null
    //  RET: CNodeRef * - its proxy, or null
    //
    CNodeRef * ToRef( CNode * pNode )
    {
        CNodeRef * pRef = nullptr;

        if( pNode != nullptr )
        {
            pRef = pNode->getScriptRef();
            pRef->addRef();
        }

        return pRef;
    }

    //
    //  DESC: Wrappers
    //
    CSprite * GetSprite( CNodeRef & ref )                           { return Get( ref ).getSprite(); }
    CObject * GetObject( CNodeRef & ref )                           { return Get( ref ).getObject(); }
    CUIControl * GetControl( CNodeRef & ref )                       { return Get( ref ).getControl(); }
    int GetType( CNodeRef & ref )                                   { return (int)Get( ref ).getType(); }
    int GetId( CNodeRef & ref )                                     { return Get( ref ).getId(); }
    CNodeRef * GetParent( CNodeRef & ref )                          { return ToRef( Get( ref ).getParent() ); }
    CNodeRef * FindChild( const std::string & name, CNodeRef & ref ) { return ToRef( Get( ref ).findChild( NGenFunc::CalcCRC16( name ) ) ); }
    CNodeRef * GetObjectNode( CObject & object )                    { return ToRef( object.getNode() ); }

    // Every node in a strategy's tree is a CCompositeNode
    CNodeRef * Create( const std::string & dataName, const std::string & instanceName, bool active, const std::string & group, CStrategy & strategy )
    { return ToRef( strategy.create( dataName, instanceName, active, group ) ); }

    CNodeRef * ActivateNode( const std::string & name, CStrategy & strategy ) { return ToRef( strategy.activateNode( name ) ); }
    CNodeRef * GetNode( const std::string & name, CStrategy & strategy ) { return ToRef( strategy.getNode( name ) ); }

    //
    //  DESC: Destroy a head node. A null handle does nothing; a handle whose
    //        node is already freed posts a warning and does nothing.
    //  PARAM: CNodeRef * pRef - the handle, whose reference this releases
    //         CStrategy & strategy - the strategy that owns the node
    //
    void Destroy( CNodeRef * pRef, CStrategy & strategy )
    {
        if( pRef != nullptr )
        {
            CNode * pNode = pRef->get();

            // The node holds a reference while it lives, so this frees the
            // proxy only when the node is already gone
            pRef->release();

            if( pNode != nullptr )
                strategy.destroy( static_cast<CCompositeNode *>(pNode) );
            else
                NGenFunc::PostDebugMsg( "Warning: CStrategy::destroy() called with a CNode handle whose node was already destroyed." );
        }
    }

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

        // A node in a strategy's tree. Its handles are counted proxies.
        Throw( pEngine->RegisterObjectType( "CNode", 0, asOBJ_REF) );
        Throw( pEngine->RegisterObjectBehaviour("CNode", asBEHAVE_ADDREF,  "void f()", WRAP_MFN(CNodeRef, addRef),  asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectBehaviour("CNode", asBEHAVE_RELEASE, "void f()", WRAP_MFN(CNodeRef, release), asCALL_GENERIC) );

        Throw( pEngine->RegisterObjectMethod("CNode", "CSprite @ getSprite()",              WRAP_OBJ_LAST(GetSprite),    asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CNode", "CObject & getObject()",              WRAP_OBJ_LAST(GetObject),    asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CNode", "uiControl @ getControl()",           WRAP_OBJ_LAST(GetControl),   asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CNode", "ENodeType getType()",                WRAP_OBJ_LAST(GetType),      asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CNode", "int getId() const",                  WRAP_OBJ_LAST(GetId),        asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CNode", "CNode @ getParent()",                WRAP_OBJ_LAST(GetParent),    asCALL_GENERIC) );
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
