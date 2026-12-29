#include "Fieldwork.h"
#include "AlpineMode.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"
#include "Scalability.h"

void FFieldwork::Release()
{
    Held.Reset();
    PaperGrab=FVector2D(-1,-1);
    LeftStick=RightStick=FVector2D::ZeroVector;
    Game.runLatch=false;
    bFine=false;
}

float FFieldwork::DegreesPerUnit() const
{
    const bool Fine=bFine || (!Game.options.toolToggle &&
        (Held.Contains(EKeys::LeftShift)||Held.Contains(EKeys::RightShift)
        || Held.Contains(EKeys::Gamepad_LeftShoulder)));
    const float Speed=.021f+.0145f*Game.options.sensitivity;
    const float Mag=float(basin::magnification[std::size_t(Game.zoom)]);
    return Speed*(Fine && Game.page==basin::Page::Scope ? .28f : 1.f)/Mag;
}

void FFieldwork::Press(basin::Act Action)
{
    if (BookBlocked() || bQuit) return;
    const auto Before=Game.page;
    const bool Barrier=basin::book::boundary(Before,Game.pick,Action);
    if (Barrier && !SaveBook(false,true)) return;
    Game.press(Action);
    if (Barrier) SaveBook(false,true);
    if (Game.page!=Before)
    {
        Targets.Reset();
        bFine=false;
    }
}

bool FFieldwork::Keyboard(const FKey& Key,bool bRepeat)
{
    using A=basin::Act;
    const bool Menu=!Game.live();
    using P=basin::Page;
    const auto Page=Game.page;
    const bool Chart=Page==P::Map;
    const bool Kit=Page==P::Pack;
    const bool Notes=Page==P::Book;
    if (Key.IsGamepadKey())
    {
        if (Chart || Page==P::Walk || Page==P::Scope)
        {
            A Shortcut{};
            if (Key==EKeys::Gamepad_DPad_Up) Shortcut=A::Book;
            else if (Key==EKeys::Gamepad_DPad_Right)
                Shortcut=(Page==P::Scope && Game.stand>=0)?A::Next:A::Pack;
            else if (Key==EKeys::Gamepad_DPad_Down) Shortcut=A::Home;
            else if (Key==EKeys::Gamepad_DPad_Left) Shortcut=Chart?A::Mark:A::Light;
            else Shortcut=A::Point;
            if (Shortcut!=A::Point)
            {
                if (!bRepeat) Press(Shortcut);
                return true;
            }
        }
        if (Key==EKeys::Gamepad_LeftTrigger && (Chart || Kit || Notes || Page==P::Scope))
        {
            if (!bRepeat) Press(Page==P::Scope?A::Focus:A::Mark);
            return true;
        }
        if (Key==EKeys::Gamepad_LeftShoulder && (Chart || Notes))
        {
            if (!bRepeat) Press(A::Next);
            return true;
        }
        if (Key==EKeys::Gamepad_FaceButton_Top && (Kit || Notes || Chart))
        {
            if (!bRepeat) Press(Chart?A::Focus:Kit?A::Book:A::Pack);
            return true;
        }
        if (Key==EKeys::Gamepad_FaceButton_Left && Kit)
        {
            if (!bRepeat) Press(A::Light);
            return true;
        }
        if (Key==EKeys::Gamepad_Special_Left && (Page==P::Title || Page==P::Pause))
        {
            if (!bRepeat) Press(A::Language);
            return true;
        }
        if (Key==EKeys::Gamepad_LeftShoulder && Page==P::Scope && Game.options.toolToggle)
        {
            if (!bRepeat) bFine=!bFine;
            return true;
        }
    }
    if (Key==EKeys::Up || Key==EKeys::Gamepad_DPad_Up || (Menu && Key==EKeys::W)) Press(A::Up);
    else if (Key==EKeys::Down || Key==EKeys::Gamepad_DPad_Down || (Menu && Key==EKeys::S)) Press(A::Down);
    else if (Key==EKeys::Left || Key==EKeys::Gamepad_DPad_Left || (Menu && Key==EKeys::A)) Press(A::Left);
    else if (Key==EKeys::Right || Key==EKeys::Gamepad_DPad_Right || (Menu && Key==EKeys::D)) Press(A::Right);
    else if (Key==EKeys::MouseScrollUp || Key==EKeys::Add || Key==EKeys::Equals
             || Key==EKeys::Gamepad_RightShoulder) Press(A::ZoomIn);
    else if (Key==EKeys::MouseScrollDown || Key==EKeys::Subtract || Key==EKeys::Hyphen
             || Key==EKeys::Gamepad_FaceButton_Left) Press(A::ZoomOut);
    else if (bRepeat) return false;
    else if (Key==EKeys::Enter || Key==EKeys::E || Key==EKeys::SpaceBar ||
             Key==EKeys::Gamepad_FaceButton_Bottom || Key==EKeys::Gamepad_RightTrigger) Press(A::Use);
    else if (Key==EKeys::Escape || Key==EKeys::BackSpace || Key==EKeys::Gamepad_FaceButton_Right
             || Key==EKeys::Gamepad_Special_Right) Press(A::Back);
    else if (Key==EKeys::LeftMouseButton)
    {
        if (Menu && (!bOffscreen || bExamPointer))
        {
            float X=0,Y=0;
            if (!bOffscreen && Controller.GetMousePosition(X,Y)) Pointer={X,Y};
            if (auto* Hit=UnderPointer()) EnterFolio(Hit->Index,Hit->Action);
            else if (Game.page==basin::Page::Map)
            {
                const auto Offset=Pointer-SheetMiddle;
                if (FMath::Abs(Offset.X)<=SheetLimit.X && FMath::Abs(Offset.Y)<=SheetLimit.Y)
                    PaperGrab=Pointer;
            }
            else if (Game.choices()==1) Press(A::Use);
        }
        else Press(A::Primary);
    }
    else if (Key==EKeys::RightMouseButton)
    {
        if (Game.page==basin::Page::Walk) Press(A::Survey);
        else Press(A::Auxiliary);
    }
    else if (Key==EKeys::T || Key==EKeys::Gamepad_FaceButton_Top) Press(A::Survey);
    else if (Key==EKeys::M || Key==EKeys::Gamepad_Special_Left) Press(A::Map);
    else if (Key==EKeys::J || Key==EKeys::Tab) Press(A::Book);
    else if (Key==EKeys::I) Press(A::Pack);
    else if (Key==EKeys::H || Key==EKeys::Gamepad_RightThumbstick) Press(A::Hint);
    else if (Key==EKeys::F) Press(A::Focus);
    else if (Key==EKeys::Q && (Chart || Notes || Page==P::Scope)) Press(A::Next);
    else if (Key==EKeys::N && (Game.page==basin::Page::Map || Game.page==basin::Page::Book
        || Game.page==basin::Page::Pack)) Press(A::Mark);
    else if (Key==EKeys::L) Press(A::Light);
    else if (Key==EKeys::Home || Key==EKeys::R) Press(A::Home);
    else if (Key==EKeys::F2) Press(A::Language);
    else if (Key==EKeys::LeftShift || Key==EKeys::RightShift || Key==EKeys::Gamepad_LeftThumbstick)
    {
        if (Game.options.walkToggle && Game.page==basin::Page::Walk) Game.runLatch=!Game.runLatch;
        if (Game.options.toolToggle && Game.page==basin::Page::Scope) bFine=!bFine;
    }
    else return false;
    return true;
}

bool FFieldwork::Key(const FInputKeyEventArgs& Event)
{
    if (Exercise && !bScriptEvent) return true;
    const auto& K=Event.Key;
    if (bQuit) return true;
    if (BookBlocked())
    {
        if (Event.Event==IE_Pressed) BookKey(K);
        return true;
    }
    const float A=Event.AmountDepressed;
    if (Event.Event==IE_Axis)
    {
        if (K==EKeys::MouseX || K==EKeys::MouseY)
        {
            if (Game.live())
            {
                if (FMath::Abs(A)>.01f) bControllerHints=false;
                const double Delta=A*DegreesPerUnit();
                if (K==EKeys::MouseX) Game.look(Delta,0);
                else Game.look(0,Game.options.invert ? -Delta : Delta);
            }
            return true;
        }
        const float Axis=FMath::Abs(A)<.19f ? 0.f : FMath::Sign(A)*(FMath::Abs(A)-.19f)/.81f;
        if (Axis!=0 && K.IsGamepadKey()) bControllerHints=true;
        if (K==EKeys::Gamepad_LeftX) LeftStick.X=Axis;
        else if (K==EKeys::Gamepad_LeftY) LeftStick.Y=Axis;
        else if (K==EKeys::Gamepad_RightX) RightStick.X=Axis;
        else if (K==EKeys::Gamepad_RightY) RightStick.Y=Axis;
        else return false;
        return true;
    }
    if (Event.Event==IE_Released)
    {
        if (K==EKeys::LeftMouseButton && PaperGrab.X>=0)
        {
            if (Game.page==basin::Page::Map && (PaperGrab-Pointer).SizeSquared()<25.)
            {
                const auto Offset=(PaperGrab-SheetMiddle)/PaperScale;
                Game.markMap(Game.mapCenter+basin::Point{Offset.X,Offset.Y});
            }
            PaperGrab=FVector2D(-1,-1);
        }
        return Held.Remove(K)>0;
    }
    if (Event.Event==IE_Pressed || Event.Event==IE_DoubleClick || Event.Event==IE_Repeat)
    {
        Held.Add(K);
        if (Event.Event!=IE_Repeat) bControllerHints=K.IsGamepadKey();
        if (Keyboard(K,Event.Event==IE_Repeat)) return true;
        return K==EKeys::W || K==EKeys::A || K==EKeys::S || K==EKeys::D;
    }
    return false;
}

FFieldwork::FTarget* FFieldwork::UnderPointer()
{
    for (int32 I=Targets.Num()-1;I>=0;--I)
    {
        auto& R=Targets[I];
        if (Pointer.X>=R.X && Pointer.X<=R.X+R.W && Pointer.Y>=R.Y && Pointer.Y<=R.Y+R.H)
            return &R;
    }
    return nullptr;
}
void FFieldwork::EnterFolio(int32 Index,basin::Act Action)
{
    if (Index>=0) Game.hover(Index);
    if (Action!=basin::Act::Point) Press(Action);
}
void FFieldwork::Cursor()
{
    if (bOffscreen) return;
    const bool Live=Game.live() && !BookBlocked();
    if (bMenu==Live)
    {
        bMenu=!Live;
        Release();
        Controller.SetShowMouseCursor(bMenu);
        if (bMenu)
        {
            FInputModeGameAndUI Mode;
            Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
            Mode.SetHideCursorDuringCapture(false);
            Controller.SetInputMode(Mode);
            Pointer=FVector2D(-1,-1);
        }
        else Controller.SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    }
    if (!bMenu) return;
    double X=0,Y=0;
    if (!Controller.GetMousePosition(X,Y)) return;
    const FVector2D Next(X,Y);
    if (Pointer.X<0) { Pointer=Next; return; }
    if ((Pointer-Next).SizeSquared()<2) return;
    bControllerHints=false;
    const auto Diff=Next-Pointer;
    if (!BookBlocked() && Game.page==basin::Page::Map && Held.Contains(EKeys::LeftMouseButton)
        && PaperGrab.X>=0 && (PaperGrab-Next).SizeSquared()>=25. && Game.mapZoom>1.)
    {
        const double Scale=FMath::Max(.2,double(PaperScale));
        Game.dragMap(-Diff.X/Scale,-Diff.Y/Scale);
    }
    Pointer=Next;
    auto* Hit=UnderPointer();
    if (!BookBlocked() && Hit && Hit->Index>=0 && Game.page!=basin::Page::Book) Game.hover(Hit->Index);
}

void FFieldwork::Update(float Delta)
{
    if (BookBlocked() || bQuit) return;
    basin::Control Axis;
    auto HeldAxis=[&](const FKey& A,const FKey& B){ return double(Held.Contains(A))-double(Held.Contains(B)); };
    Axis.forward=HeldAxis(EKeys::W,EKeys::S)+LeftStick.Y;
    Axis.right=HeldAxis(EKeys::D,EKeys::A)+LeftStick.X;
    auto Aim=[&](double Amount)
    {
        if (Game.page==basin::Page::Map) return Amount;
        return Amount*(.35+.65*FMath::Abs(Amount))*(.52+.08*Game.options.sensitivity);
    };
    Axis.yaw=HeldAxis(EKeys::Right,EKeys::Left)+Aim(RightStick.X);
    const bool Flip=Game.options.invert && Game.live();
    Axis.pitch=HeldAxis(EKeys::Up,EKeys::Down)+Aim(RightStick.Y)*(Flip?-1.:1.);
    if (Game.page==basin::Page::Map)
    {
        Axis.forward+=Axis.pitch;
        Axis.right+=Axis.yaw;
    }
    Axis.fast=Held.Contains(EKeys::LeftShift)||Held.Contains(EKeys::RightShift)||Held.Contains(EKeys::Gamepad_LeftThumbstick);
    Axis.fine=bFine || (!Game.options.toolToggle && (Axis.fast||Held.Contains(EKeys::Gamepad_LeftShoulder)));
    Game.advance(Delta,Axis);
    SaveBook();
}

void FFieldwork::ApplyPreferences()
{
    const auto& O=Game.options;
    if (AppliedQuality!=O.quality || AppliedScale!=O.scale)
    {
        Scalability::FQualityLevels Levels;
        Levels.SetFromSingleQualityLevel(O.quality);
        Levels.ResolutionQuality=float(O.scale);
        Scalability::SetQualityLevels(Levels);
        AppliedQuality=O.quality;
        AppliedScale=O.scale;
    }
    if (bOffscreen || !GEngine || !GEngine->GetGameUserSettings()) return;
    auto* Settings=GEngine->GetGameUserSettings();
    if (AppliedRate!=O.limit || AppliedVsync!=int32(O.verticalSync))
    {
        static constexpr float Caps[]={30,60,90,120};
        Settings->SetFrameRateLimit(Caps[O.limit]);
        Settings->SetVSyncEnabled(O.verticalSync);
        GEngine->SetMaxFPS(Caps[O.limit]);
        if (auto* Sync=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync")))
            Sync->Set(int32(O.verticalSync),ECVF_SetByGameSetting);
        AppliedRate=O.limit;
        AppliedVsync=int32(O.verticalSync);
    }
    if (AppliedWidth!=O.window)
    {
        const auto Desktop=Settings->GetDesktopResolution();
        const int32 W=O.window==0 ? 1600 : 1920;
        const int32 H=O.window==0 ? 900 : 1080;
        const bool Fill=O.window==2;
        const double Scale=Desktop.X>0 && Desktop.Y>0 ? FMath::Min(1.,FMath::Min(Desktop.X*.96/W,Desktop.Y*.91/H)) : 1.;
        Settings->SetFullscreenMode(Fill ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
        Settings->SetScreenResolution(Fill ? Desktop : FIntPoint(int32(W*Scale),int32(H*Scale)));
        Settings->ApplyResolutionSettings(AppliedWidth==-1);
        AppliedWidth=O.window;
    }
}
