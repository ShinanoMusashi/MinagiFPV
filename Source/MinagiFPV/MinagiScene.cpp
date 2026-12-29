#include "MinagiPilot.h"
#include "MinagiHull.h"
#include "MinagiBasin.h"
#include "MinagiWash.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#endif
#include "RenderingThread.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkyLightComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialRenderProxy.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"

namespace MinagiScene
{
struct FPoint
{
    float P[3],N[3],UV[2];
    uint8 Colour[4];
};
struct FGroup
{
    ANSICHAR Tile[32];
    uint32 Flags,Vertices,Indices;
};
static_assert(sizeof(FPoint)==36 && sizeof(FGroup)==44);
UMaterialInterface* GetMat(const TCHAR* Name)
{
    return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Materials/%s.%s"),Name,Name));
}
UProceduralMeshComponent* AddSurface(AActor* Outer,FProcMeshSection& Mesh,UMaterialInterface* Mat,bool Shadow)
{
    auto* C=NewObject<UProceduralMeshComponent>(Outer);
    C->SetupAttachment(Outer->GetRootComponent());
    
    C->SetCanEverAffectNavigation(false);
    C->SetMobility(EComponentMobility::Static);
    C->SetCollisionProfileName(TEXT("NoCollision"));
    C->SetCollisionObjectType(ECC_WorldStatic);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    C->SetCastShadow(Shadow);
    C->SetMaterial(0,Mat);
    Mesh.bEnableCollision=false;
    C->RegisterComponent();
    C->SetProcMeshSection(0,Mesh);

    return C;
}
// Preserve the unwrapped Tripo highlights after reducing the silhouette. A world-axis
// tangent would rotate the relief at every turn around the bark or a rock edge.
void ChartBasis(FProcMeshSection& Mesh)
{
    auto& Points=Mesh.ProcVertexBuffer;
    auto& Ix=Mesh.ProcIndexBuffer;
    TArray<FVector> Along,Across;
    Along.SetNumZeroed(Points.Num());
    Across.SetNumZeroed(Points.Num());
    for(int32 I=0;I<Ix.Num();I+=3)
    {
        const auto& A=Points[Ix[I]];
        const auto& B=Points[Ix[I+1]];
        const auto& C=Points[Ix[I+2]];
        const FVector E=B.Position-A.Position,F=C.Position-A.Position;
        const FVector2D T=B.UV0-A.UV0,U=C.UV0-A.UV0;
        const double D=T.X*U.Y-T.Y*U.X;
        if(FMath::Abs(D)<1.e-11)continue;
        // Normalise before accumulating, so degenerate slivers don't dominate at a seam.
        const double S=D<0.?-1.:1.;
        const FVector X=(E*U.Y-F*T.Y).GetSafeNormal(1.e-18)*S;
        const FVector Y=(F*T.X-E*U.X).GetSafeNormal(1.e-18)*S;
        for (int32 J=I;J<I+3;++J)
        {
            Along[Ix[J]]+=X; Across[Ix[J]]+=Y;
        }
    }
    for(int32 I=0;I<Points.Num();++I)
    {
        auto& P=Points[I];
        const FVector N=P.Normal.GetSafeNormal();
        const FVector X=(Along[I]-N*(Along[I]|N)).GetSafeNormal();
        if(!X.IsNearlyZero())P.Tangent=FProcMeshTangent(X,((N^X)|Across[I])<0.);
    }
}
void PutVertex(FProcMeshSection& Mesh,FVector P,FVector N,FVector2D UV)
{
    FProcMeshVertex V;
    V.Position=P; V.Normal=N; V.UV0=UV; V.Color=FColor::White;
    Mesh.SectionLocalBox+=P;
    Mesh.ProcVertexBuffer.Add(V);
}
}

bool AMinagiPilot::BuildLake()
{
    using namespace MinagiScene;
    const double Start=FPlatformTime::Seconds();
    Hull=MakeShared<FMinagiHull>();
    Basin=MakeShared<FMinagiBasin>();
    Wash=MakeShared<FMinagiWash>();
    UTexture2D* Grass=nullptr;
    UTexture2D* Patches=nullptr;
    Wash->Prepare(Grass,Patches);
    StemField=Grass;WakeField=Patches;
    Hull->Tris.Reserve(2190000);
    Hull->Surfaces.Reserve(2190000);
    Station=GetWorld()->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(Station);
    Station->SetRootComponent(Root);
    Root->SetMobility(EComponentMobility::Static);
    Root->RegisterComponent();
    auto* Base=GetMat(TEXT("M_Station"));
    auto* Grove=GetMat(TEXT("M_Grove"));
    auto* Dome=GetMat(TEXT("M_Sky"));
    auto* Water=GetMat(TEXT("M_Lake"));
    Link=GetMat(TEXT("M_Link"));
    auto* Immersion=GetMat(TEXT("M_Submerge"));
    if(Immersion)Submerge=UMaterialInstanceDynamic::Create(Immersion,this);
    WorldSky=MakeShared<FMinagiWeather>();
    if(Link) CameraGlass=UMaterialInstanceDynamic::Create(Link,this);
    TArray<uint8> Bytes;
    if (!Base||!Grove||!Dome||!Water||!Link||!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Flight/Minagi.bin")))) return false;
    if (Bytes.Num()<8||FMemory::Memcmp(Bytes.GetData(),"MNG1",4)!=0)return false;
    uint32 Count;
    FMemory::Memcpy(&Count,Bytes.GetData()+4,4);
    int64 Cursor=8, Faces=0, HitFaces=0;
    TArray<uint8> SunBytes;
    if (!FFileHelper::LoadFileToArray(SunBytes,*(FPaths::ProjectContentDir()/TEXT("Flight/Minagi.sun"))) || SunBytes.Num()<12 ||
        FMemory::Memcmp(SunBytes.GetData(),"SUN2",4)!=0) return false;
    uint32 BaseLength=0, Groups=0;
    FMemory::Memcpy(&BaseLength,SunBytes.GetData()+4,4);
    FMemory::Memcpy(&Groups,SunBytes.GetData()+8,4);
    if(BaseLength!=uint32(Bytes.Num())||Groups!=Count) return false;
    int64 SunCursor=12;
    TMap<FString,UMaterialInstanceDynamic*> Palette;
    TSet<UMaterialInterface*> Surfaces={Base,Grove,Dome,Water,Link.Get()};
    if(Immersion)Surfaces.Add(Immersion);
    TArray<UPrimitiveComponent*> Hidden;
    for(uint32 I=0;I<Count;++I)
    {
        if(Cursor+static_cast<int64>(sizeof(FGroup))>Bytes.Num())return false;
        FGroup G;
        FMemory::Memcpy(&G,Bytes.GetData()+Cursor,sizeof(G));
        Cursor+=sizeof(G);
        if(G.Indices%3||G.Vertices>12000000||G.Indices>36000000||G.Tile[31]||
           Cursor+36ll*G.Vertices+4ll*G.Indices>Bytes.Num())return false;
        if(SunCursor+sizeof(G)+2ll*G.Vertices>uint64(SunBytes.Num()) ||
           FMemory::Memcmp(SunBytes.GetData()+SunCursor,&G,sizeof(G))!=0) return false;
        SunCursor+=sizeof(G);
        const uint8* Illumination=SunBytes.GetData()+SunCursor;
        SunCursor+=2ll*G.Vertices;
        FString Key(ANSI_TO_TCHAR(G.Tile));
        // Shadow-casting Blade packets are the crown and woody canopy.
        // The station's non-casting Blade packets are its grass ribbons.
        const bool bReed=Key==TEXT("Blade~") && !(G.Flags&2);
        const bool bSward=Key==TEXT("Sward~Clump");
        if(bReed)Key=TEXT("Reed~");
        UMaterialInstanceDynamic*& MID=Palette.FindOrAdd(Key);
        if (!MID)
        {
            const bool bFoliage=Key==TEXT("Grove");
            FString Tag,Image=Key;
            if(Key.StartsWith(TEXT("Rid")))Tag=TEXT("Range");
            else if(Key.Contains(TEXT("~")))Key.Split(TEXT("~"),&Tag,&Image);
            UMaterialInterface* Surface=Tag.IsEmpty()?(bFoliage?Grove:Base):GetMat(*(FString(TEXT("M_"))+Tag));
            if(!Surface){ UE_LOG(LogTemp,Error,TEXT("MINAGI missing surface %s"),*Tag);return false; }
            Surfaces.Add(Surface);
            MID=UMaterialInstanceDynamic::Create(Surface,Station);
            WorldSky->Surfaces.Add(MID);
            if(Tag==TEXT("Apron")||Tag==TEXT("Court")||Tag==TEXT("Paving"))
            {
                if(!(G.Flags&4))return false; // never allow a mirror read/write feedback loop
                WorldSky->Decks.Add(MID);
            }
            if(bReed||bSward)MID->SetTextureParameterValue(TEXT("StemField"),StemField);
            if(!bFoliage&&!Image.IsEmpty())
            {
                FString File=FString::Printf(TEXT("/Game/Textures/T_%s.T_%s"),*Image,*Image);
                auto* Texture=LoadObject<UTexture2D>(nullptr,*File);
                if(!Texture)return false;
                MID->SetTextureParameterValue(TEXT("Albedo"),Texture);
            }
        }
        FProcMeshSection Section;
        Section.ProcVertexBuffer.SetNumUninitialized(G.Vertices);
        auto* Source=reinterpret_cast<const FPoint*>(Bytes.GetData()+Cursor);
        for(uint32 J=0;J<G.Vertices;++J)
        {
            auto& V=Section.ProcVertexBuffer[J];
            auto& Q=Source[J];
            V.Position=FVector(Q.P[0],Q.P[1],Q.P[2]);
            V.Normal=FVector(Q.N[0],Q.N[1],Q.N[2]);
            if(V.Normal.IsNearlyZero())V.Normal=FVector::UpVector;
            V.Tangent=FProcMeshTangent((FMath::Abs(V.Normal.Z)<.94?FVector(-V.Normal.Y,V.Normal.X,0.):FVector(V.Normal.Z,0.,-V.Normal.X)).GetSafeNormal(),false);
            V.UV0=FVector2D(Q.UV[0],Q.UV[1]);
            V.UV1=FVector2D(Illumination[2*J]/255.,Illumination[2*J+1]/255.);
            V.UV2=V.UV3=FVector2D::ZeroVector;
            V.Color=FColor(Q.Colour[0],Q.Colour[1],Q.Colour[2],Q.Colour[3]);
            Section.SectionLocalBox+=V.Position;
        }
        Cursor+=G.Vertices*sizeof(FPoint);
        Section.ProcIndexBuffer.SetNumUninitialized(G.Indices);
        FMemory::Memcpy(Section.ProcIndexBuffer.GetData(),Bytes.GetData()+Cursor,4*G.Indices);
        Cursor+=4ll*G.Indices;
        for(auto Idx:Section.ProcIndexBuffer)if(Idx>=G.Vertices)return false;
        if(Key==TEXT("Ajisai~TP06")||Key==TEXT("Reef~TP09")||Key==TEXT("Lacquer~TP10")||Key==TEXT("Fern~"))
            ChartBasis(Section);
        if(bReed||bSward)Wash->IndexRoots(Section,bSward);
        if((G.Flags&4)&&(Key==TEXT("Shale~Stone")||Key==TEXT("StoneBed~")))Basin->Survey(Section);
        Faces+=G.Indices/3;
        // The Tripo pole (07) is only one of the timber packets. The other
        // stems, braces and wires were previously exported as decoration.
        const bool Visible=(G.Flags&(8|16))==0;
        const bool Bark=Key==TEXT("Bole~Bark");
        if(Visible&&((G.Flags&1)||Bark))
        {
            const FBox& Box=Section.SectionLocalBox;
            const bool OnLine=Bark&&Box.Min.Y>-445&&Box.Max.Y<-200&&Box.Min.X>-3010&&Box.Max.X<3010;
            const EMinagiSurface Type=(Key==TEXT("Pole")||OnLine)?EMinagiSurface::Pole:
                Bark?EMinagiSurface::Tree:Key==TEXT("Lacquer~TP10")?EMinagiSurface::Gate:
                (Key.StartsWith(TEXT("Reef~"))||Key.StartsWith(TEXT("Crag~"))||Key.StartsWith(TEXT("Shale~")))?
                EMinagiSurface::Rock:EMinagiSurface::Structure;
            Hull->Include(Section,Type);
        }
        else if(Visible&&(Key.IsEmpty()||Key==TEXT("Track~Rust")))
            Hull->Include(Section,Key.IsEmpty()?EMinagiSurface::Line:EMinagiSurface::Pole,true);
        HitFaces=Hull->Tris.Num();
        auto* Piece=AddSurface(Station,Section,MID,(G.Flags&2)!=0);
        if(G.Flags&4)Hidden.Add(Piece);
        if(G.Flags&8)Piece->SetVisibleInSceneCaptureOnly(true);
        if(G.Flags&16)
        {
            // Solid proxy for sun shadows only. Never replaces the visible or collidable mesh.
            Piece->SetCastHiddenShadow(true);
            Piece->SetHiddenInGame(true);
        }
        if(G.Flags>>8)Piece->SetCullDistance(float(G.Flags>>8)*100.f);
    }
    if(Cursor!=Bytes.Num()||SunCursor!=SunBytes.Num())return false;
    Wash->FinishRoots();
    SunBytes.Empty();
    UE_LOG(LogTemp,Display,TEXT("MINAGI HULL %d solid faces in %d cells"),Hull->Tris.Num(),Hull->Bins.Num());
    Bytes.Empty();
    // The equirectangular image is the original upper hemisphere from the Blender sky.
    FProcMeshSection SkyMesh;
    constexpr int Sides=128, Rows=44;
    for(int j=0;j<=Rows;j++)for(int i=0;i<=Sides;i++)
    {
        const double U=double(i)/Sides, V=double(j)/Rows;
        const double Lon=(U-.5)*2*PI, Lat=(V-.5)*PI;
        const FVector Dir(FMath::Sin(Lon)*FMath::Cos(Lat), FMath::Cos(Lon)*FMath::Cos(Lat),FMath::Sin(Lat));
        PutVertex(SkyMesh,Dir*190000.,-Dir,FVector2D(U,FMath::Min(1.,2.-2.*V)));
        if(i<Sides&&j<Rows)
        {
            uint32 A=j*(Sides+1)+i,B=A+Sides+1;
            SkyMesh.ProcIndexBuffer.Append({A,B,A+1,B,B+1,A+1});
        }
    }
    auto* SkyMat=UMaterialInstanceDynamic::Create(Dome,Station);
    WorldSky->Surfaces.Add(SkyMat);
    AddSurface(Station,SkyMesh,SkyMat,false);
    WaterRT=NewObject<UTextureRenderTarget2D>(this);
    WaterRT->RenderTargetFormat=RTF_RGBA16f;
    WaterRT->ClearColor=FLinearColor(.11f,.23f,.31f);
    WaterRT->InitAutoFormat(864,486);
    WaterRT->UpdateResourceImmediate(true);
    auto* Lake=UMaterialInstanceDynamic::Create(Water,Station);
    LakeShader=Lake;
    WorldSky->Surfaces.Add(Lake);
    for(auto M:WorldSky->Decks)if(M.IsValid())M->SetTextureParameterValue(TEXT("LakeView"),WaterRT);
    Lake->SetTextureParameterValue(TEXT("RotorMap"),WakeField);
    Lake->SetTextureParameterValue(TEXT("LakeView"),WaterRT);
    FProcMeshSection Sheet;
    for(int j=0;j<=1;j++)for(int i=0;i<=1;i++)
        PutVertex(Sheet,FVector(87000*(2*i-1),87000*(2*j-1),0),FVector::UpVector,FVector2D(i,j));
    Sheet.ProcIndexBuffer.Append({0u,2u,1u,1u,2u,3u});
    LakePlane=AddSurface(Station,Sheet,Lake,false);
    Hidden.Add(LakePlane.Get());
    if(auto* FloorMaterial=GetMat(TEXT("M_Lakebed")))
    {
        Surfaces.Add(FloorMaterial);
        auto* Bed=UMaterialInstanceDynamic::Create(FloorMaterial,Station);
        WorldSky->Surfaces.Add(Bed);
        FProcMeshSection Terrain;
        Basin->Build(Terrain);
        DeepBed=AddSurface(Station,Terrain,Bed,false);
        Hidden.Add(DeepBed.Get());
        LakeVisibility(false,false);
    }
    else {UE_LOG(LogTemp,Error,TEXT("MINAGI missing lakebed"));return false;}
    Mirror=NewObject<USceneCaptureComponent2D>(this);
    Mirror->TextureTarget=WaterRT;
    Mirror->FOVAngle=Cam->FieldOfView;
    Mirror->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDRNoAlpha;
    Mirror->bCaptureEveryFrame=false;
    Mirror->bCaptureOnMovement=false;
    Mirror->bAlwaysPersistRenderingState=true;
    Mirror->bEnableClipPlane=false;
    Mirror->ClipPlaneBase=FVector(0,0,1);
    Mirror->ClipPlaneNormal=FVector::UpVector;
    Mirror->ShowFlags.SetMotionBlur(false);
    Mirror->ShowFlags.SetTemporalAA(false);
    Mirror->ShowFlags.SetDynamicShadows(false);
    Mirror->ShowFlags.SetScreenSpaceReflections(false);
    Mirror->ShowFlags.SetAmbientOcclusion(false);
    for(auto* Part:Hidden)Mirror->HideComponent(Part);
    Mirror->RegisterComponent();

    auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>();
    auto* SunLight=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    SunLight->SetMobility(EComponentMobility::Movable);
    Sun->SetActorRotation(FVector(.78,.101,-.74).Rotation());
    SunLight->SetIntensity(5.4f);
    SunLight->SetLightColor(FLinearColor(1,.879f,.699f));
    SunLight->SetLightSourceAngle(2.1f);
    SunLight->SetDynamicShadowDistanceMovableLight(6100.f);
    SunLight->SetDynamicShadowCascades(2);
    SunLight->SetCascadeDistributionExponent(2.95f);
    auto* Air=GetWorld()->SpawnActor<AExponentialHeightFog>();
    Air->GetComponent()->SetMobility(EComponentMobility::Movable);
    Air->GetComponent()->SetFogDensity(.00121f);
    Air->GetComponent()->SetFogHeightFalloff(.13f);
    Air->GetComponent()->SetFogInscatteringColor(FLinearColor(.36f,.52f,.65f));
    Air->GetComponent()->SetStartDistance(2460.f);
    Air->GetComponent()->SetFogMaxOpacity(.19f);
    // A six-face GPU readback during a flight costs 2-4 frames on Metal.
    // Capture each preset once here, while the station is still loading.
    WorldSky->Beam=SunLight;
    WorldSky->Fog=Air->GetComponent();
    if(!CreateWeather(Surfaces))return false;
#if WITH_EDITOR
    // Standalone -game runs against uncooked assets. Avoid capturing the fallback
    // material in the skylight or the lake while cold shaders are still compiling.
    if (GetWorld()->IsGameWorld())
    {
        for(auto* Parent: Surfaces)Parent->EnsureIsComplete();
        if (GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
        FAssetCompilingManager::Get().FinishAllCompilation();
        FlushRenderingCommands();
        UE_LOG(LogTemp,Display,TEXT("MINAGI SHADERS %d parent materials prepared"),Surfaces.Num());
    }
#endif
    UE_LOG(LogTemp,Display,TEXT("MINAGI WORLD %u groups %lld triangles %lld collision %d materials built in %.2fs"),Count,Faces,HitFaces,Palette.Num(),FPlatformTime::Seconds()-Start);
    return true;
}

// The first world tick follows the loading-phase update of sky captures.
// Sampling during BeginPlay can leave nine incomplete probes queued together,
// all resampled against the opening time of day by the first viewport draw.
void AMinagiPilot::PrimeSkylights()
{
    const double ProbeStart=FPlatformTime::Seconds();
    const auto DefaultSky=Atmos;
    // Lens glare is a camera preference, not a change of radiant power.
    Atmos.Glare=1.f;
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling())GShaderCompilingManager->FinishAllCompilation();
    FAssetCompilingManager::Get().FinishAllCompilation();
#endif
    int Ready=0;
    for(int I=0;I<9;++I)
    {
        // Create the lights one by one. New components enqueue their own first
        // capture and must not see a different preset before it has finished.
        if(WorldSky->Fill.IsValid())WorldSky->Fill->SetVisibility(false);
        auto* Ambient=GetWorld()->SpawnActor<ASkyLight>();
        auto* Fill=Ambient->GetLightComponent();
        Fill->SetMobility(EComponentMobility::Movable);
        Ambient->SetActorLocation(FVector(0,1000,2400));
        Fill->SkyDistanceThreshold=135000.f;
        Fill->bLowerHemisphereIsBlack=false;
        WorldSky->Skylights[I]=WorldSky->Fill=Fill;
        Atmos.Weather=I/3;Atmos.Hour=I%3;
        ApplyWeather(false,true);
        // There is no viewport draw between the nine captures. Publish the
        // dome's updated MID uniforms before sampling the next atmosphere.
        GetWorld()->SendAllEndOfFrameUpdates();
        FlushRenderingCommands();
        ENQUEUE_RENDER_COMMAND(MinagiSkyDome)([](FRHICommandListImmediate& Cmd)
        {
            FMaterialRenderProxy::UpdateDeferredCachedUniformExpressions(Cmd);
        });
        USkyLightComponent::UpdateSkyCaptureContents(GetWorld());
        FlushRenderingCommands();
        if(Fill->GetProcessedSkyTexture())++Ready;
        const auto LightSH=Fill->GetIrradianceEnvironmentMap();
        UE_LOG(LogTemp,Verbose,TEXT("MINAGI WEATHER sky %d %.6f %.6f %.6f"),I,
            LightSH.R.V[0],LightSH.G.V[0],LightSH.B.V[0]);
    }
    UE_LOG(LogTemp,Display,TEXT("MINAGI WEATHER probes ready=%d load=%.3fs"),Ready,FPlatformTime::Seconds()-ProbeStart);
    Atmos=DefaultSky;
    WorldSky->CurrentWeather=WorldSky->CurrentHour=-1;
    ApplyWeather();
}

void AMinagiPilot::LakeVisibility(bool Wet,bool Below)
{
    if(LakeShader&&!Wet)LakeShader->SetVectorParameterValue(TEXT("SplashAt"),FLinearColor::Black);
    // The two procedural meshes stay registered and resident. Toggling
    // component visibility rebuilds the lakebed proxy (and its GPU buffers)
    // right on impact. Filter this player's view only. The reflection
    // capture already excludes both of these components independently.
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC)PC=GetWorld()->GetFirstPlayerController();
    auto View=[PC](TWeakObjectPtr<UPrimitiveComponent> Part,bool Hide)
    {
        if(!Part.IsValid())return;
        if(!PC){Part->SetVisibility(!Hide);return;}
        if(!Part->IsVisible())Part->SetVisibility(true);
        if(Hide)PC->HiddenPrimitiveComponents.AddUnique(Part);
        else PC->HiddenPrimitiveComponents.RemoveSingleSwap(Part);
    };
    View(DeepBed,!Wet);
    View(LakePlane,Below);
}

void AMinagiPilot::UpdateMirror(float Dt,bool bForce)
{
    if(!Mirror||(Fall.Wet()&&Cam->GetComponentLocation().Z<=0))return;
    const FVector Pos=ViewWing()?Cam->GetComponentLocation():GetActorLocation();
    const FRotator R=(Rx.Active()||bWing)?Cam->GetComponentRotation():GetActorRotation();
    MirrorDelay-=Dt;
    int32 W=864,H=486;
    if(auto* Client=GetWorld()->GetGameViewport(); Client&&Client->Viewport)
    {
        const auto Dim=Client->Viewport->GetSizeXY();
        if(Dim.X>32 && Dim.Y>32)H=FMath::Clamp(FMath::RoundToInt(W*double(Dim.Y)/Dim.X),176,1728);
    }
    if(WaterRT->SizeX!=W||WaterRT->SizeY!=H)
    {
        WaterRT->ResizeTarget(W,H); bForce=true;
    }
    if(!bForce && MirrorDelay>0 && LastView.Rotator().Equals(R,5.0))return;
    if(!bForce && TimeAir>2 && LastView.GetLocation().Equals(Pos,.025)&&LastView.Rotator().Equals(R,.08))return;
    LastView=ViewWing()?Cam->GetComponentTransform():GetActorTransform();
    if(Rx.Active())LastView.SetRotation(R.Quaternion());
    MirrorDelay=1.f/32.f;
    const FVector Origin(Pos.X,Pos.Y,-Pos.Z);
    const FRotator View(-R.Pitch,R.Yaw,-R.Roll);
    const FRotationMatrix Basis(View);
    const double Span=1.07*FMath::Tan(FMath::DegreesToRadians(Cam->FieldOfView*.5));
    const double Scale=0.5/Span;
    const auto Set=[&](FName Name,FVector V){
        const FLinearColor Value(V.X,V.Y,V.Z,1);
        LakeShader->SetVectorParameterValue(Name,Value);
        if(Atmos.Rain())for(auto D:WorldSky->Decks)if(D.IsValid())D->SetVectorParameterValue(Name,Value);
    };
    Set(TEXT("RefCentre"),Origin);
    Set(TEXT("RefForward"),Basis.GetUnitAxis(EAxis::X));
    Set(TEXT("RefAcross"),Basis.GetUnitAxis(EAxis::Y)*Scale);
    Set(TEXT("RefDown"),Basis.GetUnitAxis(EAxis::Z)*(-Scale*W/double(H)));
    Mirror->FOVAngle=float(FMath::RadiansToDegrees(2.*FMath::Atan(Span)));
    Mirror->SetWorldLocationAndRotation(Origin,View);
    if(bForce)Mirror->bCameraCutThisFrame=true;
    Mirror->CaptureScene();
}
