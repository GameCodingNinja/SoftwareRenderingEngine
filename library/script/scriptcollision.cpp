
//
//  FILE:  scriptcollision.cpp
//  DESC:  Sprite collision AngelScript registration. The collision calls
//         are CSprite methods that forward to the sprite's collision
//         component; every one but hasCollision() throws on a sprite with
//         no collision data. SetCollisionSignal() points the collision
//         signal slot at a script function.
//

// Physical component dependency
#include <script/scriptcollision.h>

// Game lib dependencies
#include <collision/collisioncomponent2d.h>
#include <sprite/sprite.h>
#include <strategy/strategy.h>
#include <objectdata/iobjectdata.h>
#include <script/scriptmanager.h>
#include <script/scriptglobals.h>
#include <script/scriptparam.h>
#include <utilities/exceptionhandling.h>
#include <utilities/genfunc.h>

// AngelScript lib dependencies
#include <angelscript.h>
#include <autowrapper/aswrappedcall.h>

namespace NScriptCollision
{
    //
    //  DESC: The collision signal slot's call to a script function. It holds
    //        a reference to the function, so clearing or replacing the slot
    //        releases it.
    //
    class CScriptSignal
    {
    public:

        CScriptSignal( asIScriptFunction * pFunc ) : m_pFunc( pFunc )        { m_pFunc->AddRef(); }
        CScriptSignal( const CScriptSignal & obj ) : m_pFunc( obj.m_pFunc )  { m_pFunc->AddRef(); }
        ~CScriptSignal()                                                     { m_pFunc->Release(); }
        CScriptSignal & operator=( const CScriptSignal & ) = delete;

        void operator()( CSprite & checker, CSprite & hit ) const
        {
            const CScriptParam params[] = { CScriptParam( &checker ), CScriptParam( &hit ) };
            CScriptMgr::Instance().call( m_pFunc, params );
        }

    private:

        asIScriptFunction * m_pFunc;
    };

    //
    //  DESC: Get the sprite's collision component. Throws when it has none.
    //
    CCollisionComponent2D & GetComponent( CSprite & sprite )
    {
        CCollisionComponent2D * pComponent = sprite.getCollisionComponent();

        if( pComponent == nullptr )
        {
            throw NExcept::CCriticalException( "Collision Error!",
                NGenFunc::FormatString( "Sprite (%s, %s) has no collision data.\n\n%s\nLine: %d",
                    sprite.GetObjectData().GetGroup(), sprite.GetObjectData().GetName(), __FUNCTION__, __LINE__ ) );
        }

        return *pComponent;
    }

    //
    //  DESC: Wrappers
    //
    CSprite * CheckForCollision( CStrategy & strategy, bool checkChildren, CSprite & sprite )
    { return GetComponent( sprite ).checkForCollision( strategy, checkChildren ); }

    void OffsetCollision( float x, float y, CSprite & sprite )      { GetComponent( sprite ).offsetTransform( x, y ); }
    void SetCollisionEnable( bool enable, CSprite & sprite )       { GetComponent( sprite ).setEnable( enable ); }
    bool IsCollisionEnabled( CSprite & sprite )                    { return GetComponent( sprite ).isEnabled(); }
    bool HasCollision( CSprite & sprite )                          { return sprite.getCollisionComponent() != nullptr; }

    //
    //  DESC: sweepForCollision takes five arguments, more than the
    //        autowrapper handles
    //
    void SweepForCollision( asIScriptGeneric * pScriptGen )
    {
        CStrategy * pStrategy = static_cast<CStrategy *>(pScriptGen->GetArgAddress(0));
        const float moveX = pScriptGen->GetArgFloat(1);
        const float moveY = pScriptGen->GetArgFloat(2);
        const float maxStep = pScriptGen->GetArgFloat(3);
        const bool checkChildren = pScriptGen->GetArgByte(4) != 0;
        CSprite & sprite = *static_cast<CSprite *>(pScriptGen->GetObject());

        pScriptGen->SetReturnAddress( GetComponent( sprite ).sweepForCollision( *pStrategy, moveX, moveY, maxStep, checkChildren ) );
    }

    //
    //  DESC: Point the collision signal at a script function, or clear it with null
    //  NOTE: A handle passed by value belongs to the called function, so the
    //        argument's reference is released once the slot holds its own
    //
    void SetCollisionSignal( asIScriptGeneric * pScriptGen )
    {
        asIScriptFunction * pFunc = static_cast<asIScriptFunction *>(pScriptGen->GetArgObject(0));

        if( pFunc != nullptr )
        {
            CCollisionComponent2D::setSignal( CScriptSignal( pFunc ) );
            pFunc->Release();
        }
        else
        {
            CCollisionComponent2D::clearSignal();
        }
    }

    //
    //  DESC: Register the collision calls on CSprite and the collision
    //        signal. Register CSprite and CStrategy first.
    //
    void Register()
    {
        using namespace NScriptGlobals; // Used for Throw

        asIScriptEngine * pEngine = CScriptMgr::Instance().getEnginePtr();

        Throw( pEngine->RegisterObjectMethod("CSprite", "CSprite @ checkForCollision(CStrategy &, bool checkChildren = false)", WRAP_OBJ_LAST(CheckForCollision), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "CSprite @ sweepForCollision(CStrategy &, float moveX, float moveY, float maxStep, bool checkChildren = false)", asFUNCTION(SweepForCollision), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "void offsetCollision(float x, float y = 0)", WRAP_OBJ_LAST(OffsetCollision),    asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "void setCollisionEnable(bool)",              WRAP_OBJ_LAST(SetCollisionEnable), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "bool isCollisionEnabled()",                  WRAP_OBJ_LAST(IsCollisionEnabled), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("CSprite", "bool hasCollision()",                        WRAP_OBJ_LAST(HasCollision),       asCALL_GENERIC) );

        // The collision signal: the sprite that checked, then the sprite it hit
        Throw( pEngine->RegisterFuncdef( "void CollisionSignal(CSprite &, CSprite &)" ) );
        Throw( pEngine->RegisterGlobalFunction( "void SetCollisionSignal(CollisionSignal @)", asFUNCTION(SetCollisionSignal), asCALL_GENERIC ) );
    }
}
