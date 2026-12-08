// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ContentBrowser/DynamicDataSource.h"
#include "Listener/FEditorListener.h"
#include "Modules/ModuleManager.h"
#include "Common/TConsoleVariableScope.h"
#include "UEVersion.h"

class FUnrealCSharpEditorModule final : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;

	virtual void ShutdownModule() override;

	void Tick(const float InDeltaTime);

	/** This function will be bound to Command. */
	void PluginButtonClicked() const;

private:
	void OnPostEngineInit();

	void OnEnginePreExit();

	void OnEditorRefreshGameplayTagTree();

	static void GeneratorInternal(const FString& InPlatformName, bool bForceCompileInterop, bool bIsPrepared);

#if UE_F_REFERENCER_FINDER_ALLOW_PARALLEL_COLLECTION
	static void ApplySingleThreadedReferenceCollection();

	static void RevertSingleThreadedReferenceCollection();
#endif

private:
	void RegisterMenus();

public:
	static void UpdatePackagingSettings();

	static void Generator(const FString& InPlatformName, bool bForceCompileInterop = false);

private:
	TSharedPtr<class FUnrealCSharpPlayToolBar> UnrealCSharpPlayToolBar;

	TSharedPtr<class FUnrealCSharpBlueprintToolBar> UnrealCSharpBlueprintToolBar;

	FDelegateHandle OnPostEngineInitDelegateHandle;

	FDelegateHandle OnEnginePreExitDelegateHandle;

	FDelegateHandle OnEditorRefreshGameplayTagTreeDelegateHandle;

	FDelegateHandle OnFilesLoadedDelegateHandle;

	TUniquePtr<FAutoConsoleCommand> CodeAnalysisConsoleCommand;

	TUniquePtr<FAutoConsoleCommand> SolutionGeneratorConsoleCommand;

	TUniquePtr<FAutoConsoleCommand> CompileConsoleCommand;

	TUniquePtr<FAutoConsoleCommand> GeneratorConsoleCommand;

	TUniquePtr<FAutoConsoleCommand> SetActiveConsoleCommand;

#if UE_F_REFERENCER_FINDER_ALLOW_PARALLEL_COLLECTION
	static TUniquePtr<TConsoleVariableScope<int32>> SingleThreadedReferenceCollectionScope;
#endif

	FEditorListener EditorListener;

	FTSTicker::FDelegateHandle TickHandle;

	bool bHasTicked{};

	TStrongObjectPtr<UDynamicDataSource> DynamicDataSource;

	TUniquePtr<class FCSharpMixinEditorListener> MixinEditorListener;
};
