#include "Fieldwork.h"
#include "FieldShelf.h"
#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

namespace
{
struct FPageDispatch
{
    // Own the queue for the lifetime of the journal. Shutdown does not
    // depend on a global pool accepting new work or a game-thread callback.
    TUniquePtr<FQueuedThreadPool> Thread;
    TFuture<basin::book::Answer> Pending;
    basin::book::Answer Immediate;
    FPageDispatch()
    {
        if (FPlatformProcess::SupportsMultithreading())
        {
            Thread.Reset(FQueuedThreadPool::Allocate());
            if (Thread && !Thread->Create(1,256*1024,TPri_Normal,TEXT("SurveyJournal")))
                Thread.Reset();
        }
    }

    static basin::book::Answer run(const basin::book::Ticket& Job)
    {
        return basin::book::commit(Job);
    }
    void start(basin::book::Ticket Job)
    {
        if (!Thread) { Immediate=run(Job); return; }
        Pending=AsyncPool(*Thread,[Copy=MoveTemp(Job)]()
        {
            return run(Copy);
        });
    }
    bool ready() const { return !Thread || Pending.IsReady(); }
    basin::book::Answer finish() { return Thread?Pending.Get():Immediate; }
};
}

struct FFieldWriter
{
    // Destruction is in reverse order. The lease outlives the final write.
    basin::book::Lease Access;
    basin::book::Journal<FPageDispatch> Line;
};

void FFieldwork::BookFailure(basin::book::Issue Problem)
{
    if (!BookBlocked()) bWarningEnglish=Game.options.english;
    BookIssue=Problem;
    bConfirmDiscard=false;
    WritingSince=CheckedUntil=0;
    Targets.Reset();
    Release();
    if (bOffscreen) bProofError=true;
}

void FFieldwork::ReadBook()
{
    using Problem=basin::book::Issue;
    bOpeningBook=true;
    bRecovered=false;
    if (!bReady) { BookFailure(Problem::Invalid); return; }
    FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Fieldbook"));
    FPaths::MakePlatformFilename(Folder);
    if (!IFileManager::Get().MakeDirectory(*Folder,true)) { BookFailure(Problem::Storage); return; }
    auto Opened=MakeShared<FFieldWriter>();
    auto Result=Opened->Access.acquire(*Folder);
    basin::book::Pair Rows;
    if (Result==Problem::Clear) Result=basin::book::inspect(Opened->Access.names(),Rows);
    if (Result==Problem::Clear) Result=Opened->Line.open(Opened->Access.names(),Rows,Terrain,Game.paths());
    if (Result!=Problem::Clear)
    {
        BookFailure(Result);
        return;
    }
    Writer=Opened;
    Saved=Writer->Line.confirmed();
    if (Saved.generation)
    {
        Game.field=Saved.record;
        Game.options=Saved.preferences;
        bRecovered=Game.field.active;
    }
    BookIssue=Problem::Clear;
    bOpeningBook=false;
}

bool FFieldwork::SaveBook(bool bForce,bool bBarrier)
{
    if (!bReady || !Writer || BookBlocked()) return false;
    auto& Queue=Writer->Line;
    const auto Before=Saved.generation;
    const bool Accepted=Queue.submit(Game,Terrain,bForce,bBarrier);
    if (Before!=Queue.confirmed().generation)
    {
        Saved=Queue.confirmed();
        CheckedUntil=FPlatformTime::Seconds()+.64;
    }
    if (!Accepted)
    {
        BookFailure(Queue.issue());
        return false;
    }
    if (!Queue.pending()) WritingSince=0;
    else if (!WritingSince) WritingSince=FPlatformTime::Seconds();
    return true;
}

void FFieldwork::BookKey(const FKey& Key)
{
    using A=basin::Act;
    bControllerHints=Key.IsGamepadKey();
    A Choice=A::Point;
    if (Key==EKeys::LeftMouseButton)
    {
        if (const auto* Hit=UnderPointer()) Choice=Hit->Action;
    }
    else if (Key==EKeys::E || Key==EKeys::Enter || Key==EKeys::Gamepad_FaceButton_Bottom) Choice=A::Use;
    else if (Key==EKeys::Escape || Key==EKeys::RightMouseButton || Key==EKeys::Gamepad_FaceButton_Right) Choice=A::Back;
    else if (Key==EKeys::F2 || Key==EKeys::Gamepad_Special_Left) Choice=A::Language;
    if (Choice==A::Language) { bWarningEnglish=!bWarningEnglish; return; }
    if (Choice==A::Back)
    {
        bConfirmDiscard=!bConfirmDiscard;
        Targets.Reset();
        return;
    }
    if (Choice!=A::Use) return;
    Release();
    Targets.Reset();
    if (bConfirmDiscard)
    {
        bQuit=true;
        FadeSound();
        return;
    }
    if (bOpeningBook)
    {
        ReadBook();
        if (!BookBlocked()) Game.title();
        return;
    }
    if (!Writer) return;
    auto& Line=Writer->Line;
    if (!Line.retry()) { BookFailure(Line.issue()); return; }
    BookIssue=basin::book::Issue::Clear;
    // The failed tick may have changed another setting before discovering a
    // prior write failure. Capture it only after the older batch is verified.
    SaveBook(false,true);
}

void FFieldwork::CloseBook()
{
    if (!Writer) return;
    // The game menu drains on its normal exit path. EndPlay is also called
    // by an orderly external window close, possibly between input and Tick.
    if (!bProofDone && !bQuit)
    {
        if (BookIssue==basin::book::Issue::Storage && Writer->Line.retry())
            BookIssue=basin::book::Issue::Clear;
        if (!BookBlocked()) SaveBook(Game.field.active,true);
    }
    Writer->Line.pump(true);
    Writer.Reset();
}
