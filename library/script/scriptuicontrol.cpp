
//
//  FILE:  scriptuicontrol.cpp
//  DESC:  CUIControl AngelScript registration as uiControl, with the
//         Vulkan engine's names. Calls for one control type throw on
//         another type, which becomes a script exception. Calls that
//         can find no control return a handle (uiControl@) that may be null.
//

// Physical component dependency
#include <script/scriptuicontrol.h>

// Game lib dependencies
#include <gui/uicontrol.h>
#include <gui/uibuttonlist.h>
#include <gui/uicheckbox.h>
#include <gui/uislider.h>
#include <gui/uiprogressbar.h>
#include <gui/uiscrollbox.h>
#include <gui/uimeter.h>
#include <script/scriptmanager.h>
#include <script/scriptglobals.h>
#include <script/scriptobject.h>
#include <utilities/exceptionhandling.h>
#include <utilities/genfunc.h>

// AngelScript lib dependencies
#include <angelscript.h>
#include <autowrapper/aswrappedcall.h>

namespace NScriptUIControl
{
    //
    //  DESC: Get the control as a type. Throws if it's another type.
    //
    template<typename T>
    T & as( CUIControl & control, EControlType type, const char * pTypeName )
    {
        if( control.getType() != type )
        {
            throw NExcept::CCriticalException( "Script Control Error!",
                NGenFunc::FormatString( "Control \"%s\" isn't a %s.\n\n%s\nLine: %d",
                    control.getName(), pTypeName, __FUNCTION__, __LINE__ ) );
        }

        return static_cast<T &>(control);
    }

    CUIButtonList & asButtonList( CUIControl & control ) { return as<CUIButtonList>( control, EControlType::BUTTON_LIST, "button list" ); }
    CUICheckBox & asCheckBox( CUIControl & control )     { return as<CUICheckBox>( control, EControlType::CHECK_BOX, "check box" ); }
    CUISlider & asSlider( CUIControl & control )         { return as<CUISlider>( control, EControlType::SLIDER, "slider" ); }
    CUIProgressBar & asProgressBar( CUIControl & control ) { return as<CUIProgressBar>( control, EControlType::PROGRESS_BAR, "progress bar" ); }
    CUIScrollBox & asScrollBox( CUIControl & control )   { return as<CUIScrollBox>( control, EControlType::SCROLL_BOX, "scroll box" ); }
    CUIMeter & asMeter( CUIControl & control )           { return as<CUIMeter>( control, EControlType::METER, "meter" ); }

    //
    //  DESC: Wrappers
    //
    void ChangeState( int state, CUIControl & control )                { control.changeState( static_cast<EControlState>(state) ); }
    void SetActionType( const std::string & type, CUIControl & control ) { control.setActionType( type ); }
    CUIControl * FindControl( const std::string & name, CUIControl & control ) { return control.findControl( name ); }
    uint Size( CUIControl & control )                                  { return (uint)control.size(); }

    // Button list
    int GetActiveIndex( CUIControl & control )                         { return asButtonList( control ).getActiveIndex(); }
    void SetActiveIndex( int index, CUIControl & control )             { asButtonList( control ).setActiveIndex( index ); }

    // Check box
    bool GetToggleState( CUIControl & control )                        { return asCheckBox( control ).getToggleState(); }
    void SetToggleState( bool value, CUIControl & control )            { asCheckBox( control ).setToggleState( value ); }

    // Progress bar
    void SetProgressBarValue( float value, CUIControl & control )      { asProgressBar( control ).setProgressBarValue( value ); }
    float GetProgressBarValue( CUIControl & control )                  { return asProgressBar( control ).getProgressBarValue(); }
    void IncProgressBarValue( float value, CUIControl & control )      { asProgressBar( control ).incProgressBarValue( value ); }
    void SetProgressBarMinValue( float value, CUIControl & control )   { asProgressBar( control ).setProgressBarMinValue( value ); }
    float GetProgressBarMinValue( CUIControl & control )               { return asProgressBar( control ).getProgressBarMinValue(); }
    void SetProgressBarMaxValue( float value, CUIControl & control )   { asProgressBar( control ).setProgressBarMaxValue( value ); }
    float GetProgressBarMaxValue( CUIControl & control )               { return asProgressBar( control ).getProgressBarMaxValue(); }

    // Slider
    void SetSliderPosValue( float value, CUIControl & control )        { asSlider( control ).setSliderPosValue( value ); }
    float GetSliderPosValue( CUIControl & control )                    { return asSlider( control ).getSliderPosValue(); }
    void SetSliderMinValue( float value, CUIControl & control )        { asSlider( control ).setSliderMinValue( value ); }
    void SetSliderMaxValue( float value, CUIControl & control )        { asSlider( control ).setSliderMaxValue( value ); }

    // Scroll box
    CUIControl * GetScrollBoxControl( uint index, CUIControl & control ) { return asScrollBox( control ).getScrollBoxControl( index ); }

    // Meter
    void SetMeterValue( double amount, CUIControl & control )          { asMeter( control ).setMeterValue( amount ); }
    void StartBangUp( double amount, CUIControl & control )            { asMeter( control ).startBangUp( amount ); }
    void IncBangUp( double amount, CUIControl & control )              { asMeter( control ).incBangUp( amount ); }
    void FastBang( CUIControl & control )                              { asMeter( control ).fastBang(); }
    bool IsBanging( CUIControl & control )                             { return asMeter( control ).isBanging(); }
    void ClearMeter( CUIControl & control )                            { asMeter( control ).clearMeter(); }


    //
    //  DESC: Register the class with AngelScript. Register CPoint first.
    //
    void Register()
    {
        using namespace NScriptGlobals; // Used for Throw

        asIScriptEngine * pEngine = CScriptMgr::Instance().getEnginePtr();

        // Register type
        Throw( pEngine->RegisterObjectType( "uiControl", 0, asOBJ_REF|asOBJ_NOCOUNT) );

        Throw( pEngine->RegisterObjectMethod("uiControl", "void setStringToList(string &in)",                                WRAP_MFN(CUIControl, setStringToList), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void createFontString(string &in, int spriteIndex = 0)",          WRAP_MFN_PR(CUIControl, createFontString, (const std::string &, int), void), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void createFontString(int stringIndex = 0, int spriteIndex = 0)", WRAP_MFN_PR(CUIControl, createFontString, (int, int), void),                 asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void setActionType(string &in)",                                  WRAP_OBJ_LAST(SetActionType),          asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void setExecutionAction(string &in)",                             WRAP_MFN(CUIControl, setExecutionAction), asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void changeState(int)",                                           WRAP_OBJ_LAST(ChangeState),            asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "uiControl @ findControl(string &in)",                             WRAP_OBJ_LAST(FindControl),            asCALL_GENERIC) );

        Throw( pEngine->RegisterObjectMethod("uiControl", "bool isDisabled() const",                   WRAP_MFN(CUIControl, isDisabled),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "bool isInactive() const",                   WRAP_MFN(CUIControl, isInactive),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "bool isActive() const",                     WRAP_MFN(CUIControl, isActive),           asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "bool isSelected() const",                   WRAP_MFN(CUIControl, isSelected),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "bool isSelectable() const",                 WRAP_MFN(CUIControl, isSelectable),       asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "const string & getName() const",            WRAP_MFN(CUIControl, getName),            asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "const string & getGroup() const",           WRAP_MFN(CUIControl, getGroup),           asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "const string & getFaction() const",         WRAP_MFN(CUIControl, getFaction),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "const string & getExecutionAction() const", WRAP_MFN(CUIControl, getExecutionAction), asCALL_GENERIC) );

        // Visible, position, rotation, and scale
        NScriptObject::Register( pEngine, "uiControl", false );

        // Sub control and button list
        Throw( pEngine->RegisterObjectMethod("uiControl", "uint size()",                               WRAP_OBJ_LAST(Size),                      asCALL_GENERIC) );

        // Button list
        Throw( pEngine->RegisterObjectMethod("uiControl", "int getActiveIndex() const",                WRAP_OBJ_LAST(GetActiveIndex),            asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void setActiveIndex(int)",                  WRAP_OBJ_LAST(SetActiveIndex),            asCALL_GENERIC) );

        // Check box
        Throw( pEngine->RegisterObjectMethod("uiControl", "bool getToggleState() const",               WRAP_OBJ_LAST(GetToggleState),            asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void setToggleState(bool)",                 WRAP_OBJ_LAST(SetToggleState),            asCALL_GENERIC) );

        // Progress bar
        Throw( pEngine->RegisterObjectMethod("uiControl", "void setProgressBarValue(float)",           WRAP_OBJ_LAST(SetProgressBarValue),       asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "float getProgressBarValue() const",         WRAP_OBJ_LAST(GetProgressBarValue),       asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void incProgressBarValue(float)",           WRAP_OBJ_LAST(IncProgressBarValue),       asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void setProgressBarMinValue(float)",        WRAP_OBJ_LAST(SetProgressBarMinValue),    asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "float getProgressBarMinValue() const",      WRAP_OBJ_LAST(GetProgressBarMinValue),    asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void setProgressBarMaxValue(float)",        WRAP_OBJ_LAST(SetProgressBarMaxValue),    asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "float getProgressBarMaxValue() const",      WRAP_OBJ_LAST(GetProgressBarMaxValue),    asCALL_GENERIC) );

        // Slider
        Throw( pEngine->RegisterObjectMethod("uiControl", "void setSliderPosValue(float)",             WRAP_OBJ_LAST(SetSliderPosValue),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "float getSliderPosValue() const",           WRAP_OBJ_LAST(GetSliderPosValue),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void setSliderMinValue(float)",             WRAP_OBJ_LAST(SetSliderMinValue),         asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void setSliderMaxValue(float)",             WRAP_OBJ_LAST(SetSliderMaxValue),         asCALL_GENERIC) );

        // Scroll box. Null when the index is out of range.
        Throw( pEngine->RegisterObjectMethod("uiControl", "uiControl @ getScrollBoxControl(uint)",     WRAP_OBJ_LAST(GetScrollBoxControl),       asCALL_GENERIC) );

        // Meter
        Throw( pEngine->RegisterObjectMethod("uiControl", "void setMeterValue(double)",                WRAP_OBJ_LAST(SetMeterValue),             asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void startBangUp(double)",                  WRAP_OBJ_LAST(StartBangUp),               asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void incBangUp(double)",                    WRAP_OBJ_LAST(IncBangUp),                 asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void fastBang()",                           WRAP_OBJ_LAST(FastBang),                  asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "bool isBanging() const",                    WRAP_OBJ_LAST(IsBanging),                 asCALL_GENERIC) );
        Throw( pEngine->RegisterObjectMethod("uiControl", "void clearMeter()",                         WRAP_OBJ_LAST(ClearMeter),                asCALL_GENERIC) );
    }
}
