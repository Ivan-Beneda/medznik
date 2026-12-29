#include "Fieldwork.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
FString FieldPath(uint64 Number)
{
    return FPaths::ProjectSavedDir()/TEXT("Fieldbook")/((Number&1) ? TEXT("South.sav") : TEXT("North.sav"));
}
bool ReadPage(const FString& Path,TArray<uint8>& Data)
{
    const int64 Size=IFileManager::Get().FileSize(*Path);
    if (Size<1 || Size>256) return false;
    return FFileHelper::LoadFileToArray(Data,*Path) && Data.Num()==Size;
}
}

void FFieldwork::ReadBook()
{
    bRecovered=false;
    for (uint64 I=0;I<2;++I)
    {
        const auto Path=FieldPath(I);
        TArray<uint8> Bytes;
        if (!ReadPage(Path,Bytes)) continue;
        if (Saved.read({Bytes.GetData(),std::size_t(Bytes.Num())},Terrain,Game.paths()))
        {
            Game.field=Saved.record;
            Game.options=Saved.preferences;
            bRecovered=Game.field.active;
        }
    }
}

bool FFieldwork::SaveBook(bool bForce)
{
    if (!bReady) return false;
    const auto Revision=Game.changes();
    if (Revision==Stored && !bForce) return true;
    basin::Diary Candidate{Game.options,Game.field,Saved.generation+1};
    const auto Block=Candidate.encode();
    const auto File=FieldPath(Candidate.generation);
    const auto Folder=FPaths::GetPath(File);
    basin::Diary Checkpoint;
    auto Failed=[&]()
    {
        Game.raise(basin::Alert::Unsaved,6);
        Stored=Revision;
        bProofError=true;
        return false;
    };
    if (!IFileManager::Get().MakeDirectory(*Folder,true)) return Failed();
    if (FPaths::FileExists(File))
    {
        TArray<uint8> Existing;
        const int64 Size=IFileManager::Get().FileSize(*File);
        if (Size!=0 && !ReadPage(File,Existing)) return Failed();
        basin::Diary Previous;
        if (Existing.Num()>=7 && FMemory::Memcmp(Existing.GetData(),"MEDZNIK",7)==0)
        {
            if (Previous.read({Existing.GetData(),std::size_t(Existing.Num())},Terrain,Game.paths()) &&
                Previous.generation>Saved.generation) return Failed();
        }
        else
        {
            // A power loss can leave a zero-length or fully zero-filled target.
            // Recover only if the other slot still holds our exact valid revision.
            if (!Saved.generation || (Size!=0 && Size!=int64(Block.size()))) return Failed();
            for (const uint8 Byte:Existing) if (Byte) return Failed();
            TArray<uint8> Other;
            if (!ReadPage(FieldPath(Saved.generation),Other) ||
                !Previous.read({Other.GetData(),std::size_t(Other.Num())},Terrain,Game.paths()) ||
                Previous.generation!=Saved.generation) return Failed();
        }
    }
    if (!Checkpoint.read({Block.data(),Block.size()},Terrain,Game.paths())) return Failed();
    {
        TUniquePtr<IFileHandle> Out(FPlatformFileManager::Get().GetPlatformFile().OpenWrite(*File));
        if (!Out || !Out->Write(Block.data(),int64(Block.size())) || !Out->Flush(true)) return Failed();
    }
    TArray<uint8> Verification;
    if (!ReadPage(File,Verification) || Verification.Num()!=int32(Block.size()) ||
        FMemory::Memcmp(Block.data(),Verification.GetData(),Block.size())!=0) return Failed();
    Stored=Revision;
    Saved=Checkpoint;
    return true;
}
