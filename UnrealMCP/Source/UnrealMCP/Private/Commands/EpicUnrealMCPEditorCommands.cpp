#include "Commands/EpicUnrealMCPEditorCommands.h"
#include "Commands/EpicUnrealMCPCommonUtils.h"
#include "Editor.h"
#include "EditorViewportClient.h"
#include "LevelEditorViewport.h"
#include "ImageUtils.h"
#include "HighResScreenshot.h"
#include "Engine/GameViewportClient.h"
#include "Misc/FileHelper.h"
#include "GameFramework/Actor.h"
#include "Engine/Selection.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "EditorSubsystem.h"
#include "Subsystems/EditorActorSubsystem.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "EditorAssetLibrary.h"
#include "Commands/EpicUnrealMCPBlueprintCommands.h"
#include "AssetImportTask.h"
#include "Factories/WorldFactory.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "IPythonScriptPlugin.h"

FEpicUnrealMCPEditorCommands::FEpicUnrealMCPEditorCommands()
{
}

TSharedPtr<FJsonObject> FEpicUnrealMCPEditorCommands::HandleCommand(const FString& CommandType, const TSharedPtr<FJsonObject>& Params)
{
    if (CommandType == TEXT("get_actors_in_level")) return HandleGetActorsInLevel(Params);
    if (CommandType == TEXT("find_actors_by_name")) return HandleFindActorsByName(Params);
    if (CommandType == TEXT("spawn_actor")) return HandleSpawnActor(Params);
    if (CommandType == TEXT("delete_actor")) return HandleDeleteActor(Params);
    if (CommandType == TEXT("set_actor_transform")) return HandleSetActorTransform(Params);
    if (CommandType == TEXT("spawn_blueprint_actor")) return HandleSpawnBlueprintActor(Params);
    if (CommandType == TEXT("create_level")) return HandleCreateLevel(Params);
    if (CommandType == TEXT("set_actor_physics")) return HandleSetActorPhysics(Params);
    if (CommandType == TEXT("import_asset")) return HandleImportAsset(Params);
    if (CommandType == TEXT("execute_python")) return HandleExecutePython(Params);
    
    return FEpicUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Unknown editor command: %s"), *CommandType));
}

TSharedPtr<FJsonObject> FEpicUnrealMCPEditorCommands::HandleGetActorsInLevel(const TSharedPtr<FJsonObject>& Params)
{
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    TArray<TSharedPtr<FJsonValue>> ActorArray;
    for (AActor* Actor : AllActors) if (Actor) ActorArray.Add(FEpicUnrealMCPCommonUtils::ActorToJson(Actor));
    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetArrayField(TEXT("actors"), ActorArray);
    return ResultObj;
}

TSharedPtr<FJsonObject> FEpicUnrealMCPEditorCommands::HandleFindActorsByName(const TSharedPtr<FJsonObject>& Params)
{
    FString Pattern;
    if (!Params->TryGetStringField(TEXT("pattern"), Pattern)) return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'pattern' parameter"));
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    TArray<TSharedPtr<FJsonValue>> MatchingActors;
    for (AActor* Actor : AllActors) if (Actor && Actor->GetName().Contains(Pattern)) MatchingActors.Add(FEpicUnrealMCPCommonUtils::ActorToJson(Actor));
    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetArrayField(TEXT("actors"), MatchingActors);
    return ResultObj;
}

TSharedPtr<FJsonObject> FEpicUnrealMCPEditorCommands::HandleSpawnActor(const TSharedPtr<FJsonObject>& Params)
{
    FString ActorType, ActorName;
    if (!Params->TryGetStringField(TEXT("type"), ActorType)) return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'type' parameter"));
    if (!Params->TryGetStringField(TEXT("name"), ActorName)) return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));

    FVector Location(0.0f, 0.0f, 0.0f); FRotator Rotation(0.0f, 0.0f, 0.0f); FVector Scale(1.0f, 1.0f, 1.0f);
    if (Params->HasField(TEXT("location"))) Location = FEpicUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("location"));
    if (Params->HasField(TEXT("rotation"))) Rotation = FEpicUnrealMCPCommonUtils::GetRotatorFromJson(Params, TEXT("rotation"));
    if (Params->HasField(TEXT("scale"))) Scale = FEpicUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("scale"));

    UWorld* World = GEditor->GetEditorWorldContext().World();
    if (!World) return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to get editor world"));

    FActorSpawnParameters SpawnParams; SpawnParams.Name = *ActorName;
    AActor* NewActor = nullptr;

    if (ActorType == TEXT("StaticMeshActor")) {
        AStaticMeshActor* NewMeshActor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Location, Rotation, SpawnParams);
        if (NewMeshActor) {
            FString MeshPath;
            if (Params->TryGetStringField(TEXT("static_mesh"), MeshPath)) {
                UStaticMesh* Mesh = Cast<UStaticMesh>(UEditorAssetLibrary::LoadAsset(MeshPath));
                if (Mesh) NewMeshActor->GetStaticMeshComponent()->SetStaticMesh(Mesh);
            }
        }
        NewActor = NewMeshActor;
    }
    else if (ActorType == TEXT("PointLight")) NewActor = World->SpawnActor<APointLight>(APointLight::StaticClass(), Location, Rotation, SpawnParams);
    else if (ActorType == TEXT("SpotLight")) NewActor = World->SpawnActor<ASpotLight>(ASpotLight::StaticClass(), Location, Rotation, SpawnParams);
    else if (ActorType == TEXT("DirectionalLight")) NewActor = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), Location, Rotation, SpawnParams);
    else if (ActorType == TEXT("CameraActor")) NewActor = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Location, Rotation, SpawnParams);
    else return FEpicUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Unknown actor type: %s"), *ActorType));

    if (NewActor) {
        FTransform Transform = NewActor->GetTransform(); Transform.SetScale3D(Scale); NewActor->SetActorTransform(Transform);
        return FEpicUnrealMCPCommonUtils::ActorToJsonObject(NewActor, true);
    }
    return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create actor"));
}

TSharedPtr<FJsonObject> FEpicUnrealMCPEditorCommands::HandleDeleteActor(const TSharedPtr<FJsonObject>& Params)
{
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("name"), ActorName)) return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    for (AActor* Actor : AllActors) {
        if (Actor && Actor->GetName() == ActorName) {
            TSharedPtr<FJsonObject> ActorInfo = FEpicUnrealMCPCommonUtils::ActorToJsonObject(Actor);
            Actor->Destroy();
            TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
            ResultObj->SetObjectField(TEXT("deleted_actor"), ActorInfo);
            return ResultObj;
        }
    }
    return FEpicUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor not found: %s"), *ActorName));
}

TSharedPtr<FJsonObject> FEpicUnrealMCPEditorCommands::HandleSetActorTransform(const TSharedPtr<FJsonObject>& Params)
{
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("name"), ActorName)) return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    AActor* TargetActor = nullptr;
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    for (AActor* Actor : AllActors) if (Actor && Actor->GetName() == ActorName) { TargetActor = Actor; break; }
    if (!TargetActor) return FEpicUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor not found: %s"), *ActorName));

    FTransform NewTransform = TargetActor->GetTransform();
    if (Params->HasField(TEXT("location"))) NewTransform.SetLocation(FEpicUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("location")));
    if (Params->HasField(TEXT("rotation"))) NewTransform.SetRotation(FQuat(FEpicUnrealMCPCommonUtils::GetRotatorFromJson(Params, TEXT("rotation"))));
    if (Params->HasField(TEXT("scale"))) NewTransform.SetScale3D(FEpicUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("scale")));
    TargetActor->SetActorTransform(NewTransform);
    return FEpicUnrealMCPCommonUtils::ActorToJsonObject(TargetActor, true);
}

TSharedPtr<FJsonObject> FEpicUnrealMCPEditorCommands::HandleSpawnBlueprintActor(const TSharedPtr<FJsonObject>& Params)
{
    FEpicUnrealMCPBlueprintCommands BlueprintCommands;
    return BlueprintCommands.HandleCommand(TEXT("spawn_blueprint_actor"), Params);
}

TSharedPtr<FJsonObject> FEpicUnrealMCPEditorCommands::HandleCreateLevel(const TSharedPtr<FJsonObject>& Params)
{
    FString LevelName;
    if (!Params->TryGetStringField(TEXT("name"), LevelName)) return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    FString Folder; Params->TryGetStringField(TEXT("folder"), Folder);
    if (Folder.IsEmpty()) Folder = TEXT("Levels");
    FString PackagePath = FString::Printf(TEXT("/Game/%s/%s"), *Folder, *LevelName);
    UWorldFactory* Factory = NewObject<UWorldFactory>(); Factory->WorldType = EWorldType::Editor;
    IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
    UObject* NewAsset = AssetTools.CreateAsset(LevelName, FPackageName::GetLongPackagePath(PackagePath), UWorld::StaticClass(), Factory);
    if (NewAsset) {
        TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
        ResultObj->SetStringField(TEXT("status"), TEXT("success"));
        ResultObj->SetStringField(TEXT("path"), PackagePath);
        return ResultObj;
    }
    return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create level asset"));
}

TSharedPtr<FJsonObject> FEpicUnrealMCPEditorCommands::HandleSetActorPhysics(const TSharedPtr<FJsonObject>& Params)
{
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("name"), ActorName)) return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    bool bSimulate = true; Params->TryGetBoolField(TEXT("simulate"), bSimulate);
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    for (AActor* Actor : AllActors) if (Actor && Actor->GetName() == ActorName) {
        UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(Actor->GetRootComponent());
        if (RootPrim) {
            RootPrim->SetSimulatePhysics(bSimulate);
            TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
            ResultObj->SetStringField(TEXT("status"), TEXT("success"));
            ResultObj->SetBoolField(TEXT("simulating"), bSimulate);
            return ResultObj;
        }
        return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Actor has no primitive root component"));
    }
    return FEpicUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor not found: %s"), *ActorName));
}

TSharedPtr<FJsonObject> FEpicUnrealMCPEditorCommands::HandleImportAsset(const TSharedPtr<FJsonObject>& Params)
{
    FString FilePath;
    if (!Params->TryGetStringField(TEXT("file_path"), FilePath)) return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'file_path' parameter"));
    FString DestinationPath;
    if (!Params->TryGetStringField(TEXT("destination_path"), DestinationPath)) DestinationPath = TEXT("/Game/Stadium");
    UAssetImportTask* ImportTask = NewObject<UAssetImportTask>();
    ImportTask->Filename = FilePath; ImportTask->DestinationPath = DestinationPath;
    ImportTask->bAutomated = true; ImportTask->bSave = true; ImportTask->bReplaceExisting = true;
    IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
    AssetTools.ImportAssetTasks({ ImportTask });
    if (ImportTask->GetObjects().Num() > 0) {
        TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
        ResultObj->SetStringField(TEXT("status"), TEXT("success"));
        ResultObj->SetStringField(TEXT("asset_name"), ImportTask->GetObjects()[0]->GetName());
        return ResultObj;
    }
    return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to import asset"));
}

TSharedPtr<FJsonObject> FEpicUnrealMCPEditorCommands::HandleExecutePython(const TSharedPtr<FJsonObject>& Params)
{
    FString PythonCode;
    if (!Params->TryGetStringField(TEXT("code"), PythonCode)) return FEpicUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'code' parameter"));
    bool bSuccess = IPythonScriptPlugin::Get()->ExecPythonCommand(*PythonCode);
    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("success"), bSuccess);
    return ResultObj;
}
