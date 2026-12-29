// Materials for film plates only. The game, FlyAlong and all flight passes ignore this branch.
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#endif
#include "RenderingThread.h"
namespace MinagiStudy
{
static bool Build(AActor* Station,UCameraComponent* Lens,int Style)
{
    if(Style>3)return true;
    auto* View=Station->GetWorld()->GetGameViewport();
    if(!View)return false;
    FEngineShowFlags& Flags=View->EngineShowFlags;
    Flags.SetFog(false);
    Flags.SetBloom(false);
    // Keep all G-buffer outputs for the separate albedo camera.
    TInlineComponentArray<UProceduralMeshComponent*> Pieces(Station);
    TSet<UMaterialInterface*> Used;
    TMap<UMaterialInterface*,UMaterialInstanceDynamic*> Overrides;
    int Changed=0;
    for(auto* Piece:Pieces)
    {
        UMaterialInterface* Original=Piece->GetMaterial(0);
        if(!Original||!Original->GetMaterial())continue;
        const FString Name=Original->GetMaterial()->GetName().RightChop(2);
        FString Key;
        if(Name==TEXT("Sky"))Key=Style==3?TEXT("Horizon"):TEXT("Backdrop");
        else if(Name==TEXT("Lake"))Key=Style==3?TEXT("WaterTint"):TEXT("Resin");
        else if(Style==3)continue;
        else if(Name==TEXT("Pane"))Key=TEXT("Glaze");
        else if(Name==TEXT("Sward")||Name==TEXT("Grove")||Name==TEXT("Vine")||Name==TEXT("Spray")||Name==TEXT("Far")||Name==TEXT("Range")||Name==TEXT("ReflectionLeaf"))Key=Name;
        else if(Name==TEXT("Blade")||Name==TEXT("Reed")||Name==TEXT("Cedar")||Name==TEXT("Fern")||Name==TEXT("Ajisai")||Name==TEXT("Twig"))Key=TEXT("Leaf");
        else if(Name==TEXT("Flurry")||Name==TEXT("Glow")||Name==TEXT("Drift")||Name==TEXT("Frost"))continue;
        else Key=TEXT("Plaster");
        UMaterialInstanceDynamic*& M=Overrides.FindOrAdd(Original);
        if(!M){
            const FString Source=FString::Printf(TEXT("/Game/Studies/M_%s.M_%s"),*Key,*Key);
            auto* Parent=LoadObject<UMaterialInterface>(nullptr,*Source);
            if(!Parent){UE_LOG(LogTemp,Error,TEXT("MISSING STUDY %s"),*Key);return false;}
            Used.Add(Parent);
            M=UMaterialInstanceDynamic::Create(Parent,Station);
            if(Key==Name)if(auto* Old=Cast<UMaterialInstanceDynamic>(Original))M->CopyParameterOverrides(Old);
        }
        Piece->SetMaterial(0,M);++Changed;
    }
    auto* Study=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Studies/M_Etch.M_Etch"));
    if(!Study)return false;
    Used.Add(Study);
    auto* Print=UMaterialInstanceDynamic::Create(Study,Station);
    Print->SetScalarParameterValue(TEXT("Nib"),Style==1?1.f:Style==2?0.f:2.f);
    Lens->PostProcessSettings.WeightedBlendables.Array.Reset();
    Lens->PostProcessSettings.WeightedBlendables.Array.Emplace(1.f,Print);
#if WITH_EDITOR
    for(auto* Parent:Used)Parent->EnsureIsComplete();
    if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
    FAssetCompilingManager::Get().FinishAllCompilation();
    FlushRenderingCommands();
#endif
    UE_LOG(LogTemp,Display,TEXT("STUDY style=%d %d/%d meshes %d parents"),Style,Changed,Pieces.Num(),Used.Num());
    return Changed>0;
}
}
