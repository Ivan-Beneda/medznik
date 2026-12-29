#include "Fieldwork.h"

#if WITH_EDITOR
#include "HAL/FileManager.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Development-only camera survey. Shipping verification uses controller input.
void FFieldwork::Inspect()
{
    struct Station { const TCHAR* Code; FVector At; float Heading,Pitch,Angle; };
    static const Station Views[] = {
        {TEXT("A"),{-106,28,9.09},-24,4,79},
        {TEXT("B"),{31,108,4.79},-62,5,74},
        {TEXT("C"),{-34,-119,20.49},15,1,80},
        {TEXT("Lodge"),{-151,96,14.62},-56,-4,76},
        {TEXT("Beach"),{-85,48,2.79},-8,3,72},
        {TEXT("Stone"),{140,-61,6.24},154,0,80},
        {TEXT("Saddle"),{131,98,26.74},-135,0,75},
        {TEXT("A12"),{-106,28,9.09},-23.94f,-.40f,7.5f},
        {TEXT("WestBank"),{-92,32,2.02},-72,-14,78},
        {TEXT("SouthBank"),{24,94,2.01},-111,-16,75},
        {TEXT("Outwash"),{118,-55,2.84},-155,-15,75}
    };
    static const Station House[] = {
        {TEXT("WalkIn"),{-151,96,14.62},-56,-4,77},
        {TEXT("Front"),{-122,72,12.919},-145,8,79},
        {TEXT("LogEnd"),{-143,76,13.78},-42,4,79},
        {TEXT("Lettering"),{-121,65,13.039},156,12,74},
        {TEXT("Entry"),{-124.91,67,13.05},180,-8,83},
        {TEXT("Shed"),{-149,77.24,15.04},-90,-4,80},
        {TEXT("Room"),{-127.7,66.84,13.05},178,-4,86},
        {TEXT("Wall"),{-132.08,65.48,13.05},-90,-24,83},
        {TEXT("Receiver"),{-129.14,65.22,13.05},-90,-26,76},
        {TEXT("Heater"),{-134.88,65.44,13.05},-136,-21,77},
        {TEXT("Bunks"),{-132.3,67.01,13.05},144,-3,79},
        {TEXT("Door"),{-131,68.14,13.05},-4,-3,83},
        {TEXT("Tracks"),{-130.522,66.97,13.05},-23,-49,74},
        {TEXT("Hook"),{-129.98,68.34,13.05},113,-9,73},
        {TEXT("Duplicate"),{165.74,-59,10.99},0,-49,79}
    };
    static const Station Line[] = {
        {TEXT("West"),{-84,119,4.21},34,16,81},
        {TEXT("Stop"),{-73.01,123.51,4.29},90,12,82},
        {TEXT("Lever"),{-73.248,123.51,4.29},116,-7,77},
        {TEXT("WestDrive"),{-74,131.94,4.29},-75,-8,84},
        {TEXT("Span"),{83,63,26.57},166,-1,83},
        {TEXT("East"),{158.1,30.23,31.12},52,16,82},
        {TEXT("EastDrive"),{164,35.94,30.19},90,6,82},
        {TEXT("Crown"),{172.7,37.2,36.76},165,7,63},
        {TEXT("ViewBack"),{159,39,30},162,0,74}
    };
    static const Station Hydro[] = {
        {TEXT("Jetty"),{-93,49.2,2.88},-12,-6,79},
        {TEXT("JettySide"),{-79,41.4,2.17},59,-2,83},
        {TEXT("Manifest"),{-74.23,48,2.88},17,-24,77},
        {TEXT("Crossing"),{-42.2,116,4.16},-4,-6,79},
        {TEXT("Inlet"),{-37,116,4.26},-90,-10,79},
        {TEXT("Turbine"),{-31.74,116.75,4.26},-94,-19,76},
        {TEXT("TurbineRear"),{-31,104.81,2.27},109,-4,77},
        {TEXT("Well"),{125.64,39,18.39},0,-14,76},
        {TEXT("WellBack"),{121.6,36,17.13},24,8,79}
    };
    static const Station Route[] = {
        {TEXT("Path"),{-142.6,87.79,14.4},-31,-2,77},
        {TEXT("Exit"),{-124.39,67,13.07},0,-4,79},
        {TEXT("Blind"),{-157.18,-29.65,7.24},-114,-13,82},
        {TEXT("Lens"),{-103.17,-130.91,26.39},-127,-8,73},
        {TEXT("Office"),{174.55,-100.37,7.74},-63,-3,79},
        {TEXT("Records"),{177,-105,7.74},-90,-10,81},
        {TEXT("Stake"),{165.74,-59,10.99},0,-42,77}
    };
    if (Scout==TEXT("Herd"))
    {
        constexpr int32 SetUp=142, Pause=64;
        static const TCHAR* Names[]={TEXT("Herd"),TEXT("Flank"),TEXT("Mask"),TEXT("Watch"),
                                     TEXT("Foal"),TEXT("Second"),TEXT("Gaze"),TEXT("Hock")};
        const int32 Current=FMath::Max(0,(int32(Frames)-SetUp)/Pause);
        if (Current>=int32(UE_ARRAY_COUNT(Names))) { FPlatformMisc::RequestExit(false); return; }
        if (Frames==1 || int32(Frames)==SetUp+Current*Pause)
        {
            Game.field.seconds=Current==2 ? 3.95 : 1.94+Current*1.52;
            Gait();
            const auto I=Current/4;
            const auto Subject=Game.animal(I);
            const auto Facing=basin::direction(Subject.bearing);
            const auto SubjectAt=FVector(Subject.at.x,Subject.at.y,Subject.shoulder());
            auto Offset=Facing.right()*(Current%2?.0:1.);
            if (Current%4==0) Offset=(basin::overlooks[I]-Subject.at);
            else if (Current%4==1) Offset=Facing.right()*3.77;
            else if (Current%4==2) Offset=Facing*1.94+Facing.right()*1.23;
            else Offset=Facing*(-2.117)-Facing.right()*2.68;
            const FVector Focus=Current%4==2 ? Herd[I].Head->GetComponentLocation()*.01 :
                               SubjectAt-FVector(0,0,.139);
            const auto Point=Subject.at+Offset;
            const FVector Eye(Point.x,Point.y,Current%4==0?Terrain.z(Point)+1.59:Focus.Z+.187);
            const auto Angle=(Focus-Eye).Rotation();
            Look(Eye,float(Angle.Yaw),float(Angle.Pitch),Current%4==0?14.1f:Current%4==2?25.f:45.f);
        }
        if (int32(Frames)==SetUp+Current*Pause+49)
        {
            const auto Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Survey"));
            IFileManager::Get().MakeDirectory(*Dir,true);
            const auto File=Dir/FString(Names[Current])+TEXT(".png");
            if (!FPaths::FileExists(File))
                FScreenshotRequest::RequestScreenshot(File,false,false);
        }
        return;
    }
    const bool bPath=Scout.StartsWith(TEXT("Path"));
    const bool bHydro=Scout.StartsWith(TEXT("Hydro"));
    const bool bHouse=Scout.StartsWith(TEXT("House"));
    const bool bLine=Scout.StartsWith(TEXT("Line"));
    constexpr int32 Wait = 180, Interval = 65;
    const int32 Count = Scout == TEXT("One") ? 1 : bHouse ? UE_ARRAY_COUNT(House) : bLine ? UE_ARRAY_COUNT(Line) : bHydro ? UE_ARRAY_COUNT(Hydro) : bPath ? UE_ARRAY_COUNT(Route) : UE_ARRAY_COUNT(Views);
    const int32 Frame = int32(Frames);
    if (Frame > Wait + Count * Interval) { FPlatformMisc::RequestExit(false); return; }
    for (int32 I=0; I<Count; ++I)
    {
        auto& V = bHouse ? House[I] : bLine ? Line[I] : bHydro ? Hydro[I] : bPath ? Route[I] : Views[I];
        if (Frame == 1 || Frame == Wait + I*Interval)
        {
            if (I != 0 && Frame == 1) continue;
            Look(V.At,V.Heading,V.Pitch,V.Angle);
            if (Scout == TEXT("Mist")) Weather(.26f,.85f,.23f,.16f);
            if (Scout.EndsWith(TEXT("Evening"))) Weather(.87f,.11f,.76f,.04f);
        }
        if (Frame == Wait + I*Interval + 52)
        {
            const auto Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Survey"));
            IFileManager::Get().MakeDirectory(*Dir,true);
            auto File = Dir/FString::Printf(TEXT("%s.png"),V.Code);
            if (!FPaths::FileExists(File))
            {
                UE_LOG(LogTemp,Display,TEXT("MEDZNIK inspection %s"),V.Code);
                FScreenshotRequest::RequestScreenshot(File,false,false);
            }
        }
    }
}
#endif
