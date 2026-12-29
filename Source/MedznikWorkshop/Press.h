#pragma once
#include "CoreMinimal.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

struct FMeshDescription;
namespace SurveyPress
{
FString PackageName(const FString& Label);
template<class T> T* Begin(const FString& Label)
{
    UPackage* Package = CreatePackage(*PackageName(Label));
    Package->FullyLoad();
    auto* Result = NewObject<T>(Package, *FPaths::GetCleanFilename(Label), RF_Public | RF_Standalone);
    Result->PreEditChange(nullptr);
    return Result;
}
template<class T> T* Read(const FString& Label)
{
    const FString Path = PackageName(Label) + TEXT(".") + FPaths::GetCleanFilename(Label);
    return LoadObject<T>(nullptr, *Path);
}

bool Write(UObject* Object);
bool Skin(const FString& File, const FString& Label, FMeshDescription& Geometry);
bool CompileSurface(const FString& Style);
}
