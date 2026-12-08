// Copyright Epic Games, Inc. All Rights Reserved.

#include "UnrealCSharpEditor.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "ToolMenus.h"
#include "Internationalization/Culture.h"
#include "Settings/ProjectPackagingSettings.h"
#include "Misc/ScopedSlowTask.h"
#include "Misc/Build.h"
#include "IContentBrowserDataModule.h"
#include "Interfaces/ITargetPlatform.h"
#include "Interfaces/ITargetPlatformManagerModule.h"
#include "FGameplayTagGenerator.h"
#include "GameplayTagsManager.h"
#include "Async/Async.h"
#include "FAssetGenerator.h"
#include "FClassGenerator.h"
#include "FCSharpCompiler.h"
#include "FGeneratorCore.h"
#include "FEnumGenerator.h"
#include "FStructGenerator.h"
#include "FSolutionGenerator.h"
#include "FBindingClassGenerator.h"
#include "FBindingEnumGenerator.h"
#include "UnrealCSharpEditorStyle.h"
#include "UnrealCSharpEditorCommands.h"
#include "FCodeAnalysis.h"
#include "UnrealCSharpCore.h"
#include "Delegate/FUnrealCSharpCoreModuleDelegates.h"
#include "Dynamic/FDynamicGenerator.h"
#include "ToolBar/UnrealCSharpPlayToolBar.h"
#include "ToolBar/UnrealCSharpBlueprintToolBar.h"
#include "DetailCustomization/GameContentDirectoryPathCustomization.h"
#include "DetailCustomization/ProjectDirectoryPathCustomization.h"
#include "Containers/Ticker.h"
#include "Setting/UnrealCSharpEditorSetting.h"
#include "Setting/UnrealCSharpSetting.h"
#include "Common/FScriptDomainTypeScope.h"
#include "Commandlet/GeneratorScriptCodeCommandlet.h"
#include "Mixin/FCSharpMixinEditorListener.h"
#include "UEVersion.h"

#define LOCTEXT_NAMESPACE "FUnrealCSharpEditorModule"

#if UE_F_REFERENCER_FINDER_ALLOW_PARALLEL_COLLECTION
TUniquePtr<TConsoleVariableScope<int32>> FUnrealCSharpEditorModule::SingleThreadedReferenceCollectionScope;
#endif

void FUnrealCSharpEditorModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module

#if UE_F_REFERENCER_FINDER_ALLOW_PARALLEL_COLLECTION
	ApplySingleThreadedReferenceCollection();
#endif

	UUnrealCSharpEditorSetting::RegisterSettings();

	UUnrealCSharpSetting::RegisterSettings();

	if (!IsRunningCookCommandlet())
	{
		FScriptDomainTypeScope ScriptDomainTypeScope(
			FUnrealCSharpFunctionLibrary::GetScriptDomainType(FPlatformProperties::IniPlatformName()));

		FSolutionGenerator::CopySharedProps();

		if (FUnrealCSharpFunctionLibrary::IsScriptPublishOutdated())
		{
			(void)FCSharpCompiler::Get().SyncCompile();
		}
	}

	FUnrealCSharpEditorStyle::Initialize();

	FUnrealCSharpEditorStyle::ReloadTextures();

	FUnrealCSharpEditorCommands::Register();

	auto& PropertyEditorModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");

	PropertyEditorModule.RegisterCustomPropertyTypeLayout("GameContentDirectoryPath",
	                                                      FOnGetPropertyTypeCustomizationInstance::CreateStatic(
		                                                      &FGameContentDirectoryPathCustomization::MakeInstance));

	PropertyEditorModule.RegisterCustomPropertyTypeLayout("ProjectDirectoryPath",
	                                                      FOnGetPropertyTypeCustomizationInstance::CreateStatic(
		                                                      &FProjectDirectoryPathCustomization::MakeInstance));

	PropertyEditorModule.NotifyCustomizationModuleChanged();

	UnrealCSharpPlayToolBar = MakeShared<FUnrealCSharpPlayToolBar>();

	UnrealCSharpBlueprintToolBar = MakeShared<FUnrealCSharpBlueprintToolBar>();

#if UE_F_CORE_DELEGATES_GET_ON_POST_ENGINE_INIT
	OnPostEngineInitDelegateHandle = FCoreDelegates::GetOnPostEngineInit().AddRaw(
		this, &FUnrealCSharpEditorModule::OnPostEngineInit);
#else
	OnPostEngineInitDelegateHandle = FCoreDelegates::OnPostEngineInit.AddRaw(
		this, &FUnrealCSharpEditorModule::OnPostEngineInit);
#endif

	if (!IsRunningCommandlet())
	{
		OnEditorRefreshGameplayTagTreeDelegateHandle = UGameplayTagsManager::OnEditorRefreshGameplayTagTree.AddRaw(
			this, &FUnrealCSharpEditorModule::OnEditorRefreshGameplayTagTree);
	}

	CodeAnalysisConsoleCommand = MakeUnique<FAutoConsoleCommand>(
		TEXT("UnrealCSharp.Editor.CodeAnalysis"), TEXT(""),
		FConsoleCommandDelegate::CreateLambda(
			[]()
			{
				FCSharpCompiler::Get().EnqueueTask(FCodeAnalysis::MakeCodeAnalysisTask());
			}));

	SolutionGeneratorConsoleCommand = MakeUnique<FAutoConsoleCommand>(
		TEXT("UnrealCSharp.Editor.SolutionGenerator"), TEXT(""),
		FConsoleCommandDelegate::CreateLambda(
			[]()
			{
				FScriptDomainTypeScope ScriptDomainTypeScope(
					FUnrealCSharpFunctionLibrary::GetScriptDomainType(FPlatformProperties::IniPlatformName()));

				FSolutionGenerator::Generator();
			}));

	CompileConsoleCommand = MakeUnique<FAutoConsoleCommand>(
		TEXT("UnrealCSharp.Editor.Compile"), TEXT(""),
		FConsoleCommandDelegate::CreateLambda(
			[]()
			{
				FCSharpCompiler::Get().EnqueueTask([]()
				{
					FCSharpCompiler::Get().Compile([]()
					{
					});
				});
			}));

	GeneratorConsoleCommand = MakeUnique<FAutoConsoleCommand>(
		TEXT("UnrealCSharp.Editor.Generator"), TEXT(""),
		FConsoleCommandDelegate::CreateLambda(
			[]()
			{
				Generator(FPlatformProperties::IniPlatformName());
			}));

	SetActiveConsoleCommand = MakeUnique<FAutoConsoleCommand>(
		TEXT("UnrealCSharp.Editor.SetActive"), TEXT(""),
		FConsoleCommandWithArgsDelegate::CreateLambda(
			[](const TArray<FString>& Args)
			{
				if (!Args.IsEmpty())
				{
					if (Args[0] != TEXT("0"))
					{
						FUnrealCSharpCoreModule::Get().Activate();
					}
					else
					{
						FUnrealCSharpCoreModule::Get().Deactivate();
					}
				}
			}));

	UpdatePackagingSettings();

	DynamicDataSource.Reset(NewObject<UDynamicDataSource>(GetTransientPackage(), "DynamicData"));

	DynamicDataSource->Initialize();

	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](const float DeltaTime)
	{
		Tick(DeltaTime);

		return true;
	}));

	if (IsRunningCookCommandlet())
	{
		if (const auto UnrealCSharpEditorSetting = FUnrealCSharpFunctionLibrary::GetMutableDefaultSafe<
				UUnrealCSharpEditorSetting>();
			UnrealCSharpEditorSetting != nullptr && !UnrealCSharpEditorSetting->IsSkipGenerateScriptCode())
		{
			if (const auto AssetRegistryModule = FModuleManager::LoadModulePtr<FAssetRegistryModule>(
				TEXT("AssetRegistry")))
			{
				OnFilesLoadedDelegateHandle = AssetRegistryModule->Get().OnFilesLoaded().AddLambda([]()
				{
					if (const auto TargetPlatformManager = GetTargetPlatformManager())
					{
						if (const auto& ActiveTargetPlatforms = TargetPlatformManager->GetActiveTargetPlatforms();
							!ActiveTargetPlatforms.IsEmpty())
						{
							Generator(ActiveTargetPlatforms[0]->IniPlatformName());
						}
					}
				});
			}
		}
	}

	OnEnginePreExitDelegateHandle = FCoreDelegates::OnEnginePreExit.AddRaw(
		this, &FUnrealCSharpEditorModule::OnEnginePreExit);

	if (!IsRunningCommandlet())
	{
		MixinEditorListener = MakeUnique<FCSharpMixinEditorListener>();
	}
}

void FUnrealCSharpEditorModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.

	if (OnEnginePreExitDelegateHandle.IsValid())
	{
		FCoreDelegates::OnEnginePreExit.Remove(OnEnginePreExitDelegateHandle);

		OnEnginePreExitDelegateHandle.Reset();
	}

	MixinEditorListener.Reset();

	if (UnrealCSharpBlueprintToolBar.IsValid())
	{
		UnrealCSharpBlueprintToolBar->Deinitialize();
	}

	if (UnrealCSharpPlayToolBar.IsValid())
	{
		UnrealCSharpPlayToolBar->Deinitialize();
	}

	UToolMenus::UnregisterOwner(this);

	if (OnFilesLoadedDelegateHandle.IsValid())
	{
		if (const auto AssetRegistryModule = FModuleManager::GetModulePtr<FAssetRegistryModule>(TEXT("AssetRegistry")))
		{
			AssetRegistryModule->Get().OnFilesLoaded().Remove(OnFilesLoadedDelegateHandle);
		}

		OnFilesLoadedDelegateHandle.Reset();
	}

	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);

	if (DynamicDataSource.IsValid())
	{
		DynamicDataSource->Shutdown();
	}

	DynamicDataSource.Reset();

	if (OnEditorRefreshGameplayTagTreeDelegateHandle.IsValid())
	{
		UGameplayTagsManager::OnEditorRefreshGameplayTagTree.Remove(OnEditorRefreshGameplayTagTreeDelegateHandle);

		OnEditorRefreshGameplayTagTreeDelegateHandle.Reset();
	}

	if (OnPostEngineInitDelegateHandle.IsValid())
	{
#if UE_F_CORE_DELEGATES_GET_ON_POST_ENGINE_INIT
		FCoreDelegates::GetOnPostEngineInit().Remove(OnPostEngineInitDelegateHandle);
#else
		FCoreDelegates::OnPostEngineInit.Remove(OnPostEngineInitDelegateHandle);
#endif

		OnPostEngineInitDelegateHandle.Reset();
	}

	if (FModuleManager::Get().IsModuleLoaded("PropertyEditor"))
	{
		auto& PropertyEditorModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");

		PropertyEditorModule.UnregisterCustomPropertyTypeLayout("ProjectDirectoryPath");

		PropertyEditorModule.UnregisterCustomPropertyTypeLayout("GameContentDirectoryPath");

		PropertyEditorModule.NotifyCustomizationModuleChanged();
	}

	FUnrealCSharpEditorCommands::Unregister();

	FUnrealCSharpEditorStyle::Shutdown();

	UUnrealCSharpSetting::UnregisterSettings();

	UUnrealCSharpEditorSetting::UnregisterSettings();

#if UE_F_REFERENCER_FINDER_ALLOW_PARALLEL_COLLECTION
	RevertSingleThreadedReferenceCollection();
#endif
}

void FUnrealCSharpEditorModule::Tick(const float InDeltaTime)
{
	if (!bHasTicked)
	{
		bHasTicked = true;

		IContentBrowserDataModule::Get().GetSubsystem()->ActivateDataSource("DynamicData");
	}
}

void FUnrealCSharpEditorModule::PluginButtonClicked() const
{
	Generator(FPlatformProperties::IniPlatformName());
}

void FUnrealCSharpEditorModule::OnPostEngineInit()
{
	if (!IsRunningCookCommandlet())
	{
		if (FUnrealCSharpFunctionLibrary::IsScriptPublishOutdated())
		{
			FCSharpCompiler::Get().ImmediatelyCompile();
		}
	}

	if (!UGeneratorScriptCodeCommandlet::IsRunningGeneratorScriptCodeCommandlet())
	{
		FDynamicGenerator::Generator();
	}

	RegisterMenus();
}

void FUnrealCSharpEditorModule::OnEnginePreExit()
{
	if (DynamicDataSource.IsValid())
	{
		DynamicDataSource->Shutdown();

		DynamicDataSource.Reset();
	}
}

void FUnrealCSharpEditorModule::OnEditorRefreshGameplayTagTree()
{
	FUnrealCSharpFunctionLibrary::ResetScriptChanged();

	FGameplayTagGenerator::Generator();

	if (FUnrealCSharpFunctionLibrary::IsScriptChanged())
	{
		FCSharpCompiler::Get().AsyncCompile();
	}
}

void FUnrealCSharpEditorModule::GeneratorInternal(const FString& InPlatformName,
                                                  const bool bForceCompileInterop,
                                                  const bool bIsPrepared)
{
	FScriptDomainTypeScope ScriptDomainTypeScope(FUnrealCSharpFunctionLibrary::GetScriptDomainType(InPlatformName));

	FUnrealCSharpCoreModuleDelegates::OnBeginGenerator.Broadcast();

	static FString DefaultCultureName = TEXT("en");

	const auto CurrentCultureName = FInternationalization::Get().GetCurrentCulture().Get().GetName();

	if (!CurrentCultureName.Equals(DefaultCultureName))
	{
		FInternationalization::Get().SetCurrentCulture(DefaultCultureName);
	}

	FScopedSlowTask SlowTask(bIsPrepared ? 11 : 13, LOCTEXT("GeneratingCodeAction", "Generating Code Action"));

	SlowTask.MakeDialog();

	if (!bIsPrepared)
	{
		SlowTask.EnterProgressFrame(1, LOCTEXT("GeneratingCodeAction", "Solution Generator"));

		FSolutionGenerator::Generator();

		SlowTask.EnterProgressFrame(1, LOCTEXT("GeneratingCodeAction", "Code Analysis"));

		FCodeAnalysis::CodeAnalysis();
	}

	SlowTask.EnterProgressFrame(1, LOCTEXT("GeneratingCodeAction", "Code Analysis Generator"));

	FDynamicGenerator::CodeAnalysisGenerator();

	FGeneratorCore::BeginGenerator();

	SlowTask.EnterProgressFrame(1, LOCTEXT("GeneratingCodeAction", "Class Generator"));

	FClassGenerator::Generator();

	SlowTask.EnterProgressFrame(1, LOCTEXT("GeneratingCodeAction", "Struct Generator"));

	FStructGenerator::Generator();

	SlowTask.EnterProgressFrame(1, LOCTEXT("GeneratingCodeAction", "Asset Generator"));

	FAssetGenerator::Generator();

	SlowTask.EnterProgressFrame(1, LOCTEXT("GeneratingCodeAction", "Enum Generator"));

	FEnumGenerator::Generator();

	SlowTask.EnterProgressFrame(1, LOCTEXT("GeneratingCodeAction", "GameplayTag Generator"));

	FGameplayTagGenerator::Generator();

	if (!CurrentCultureName.Equals(DefaultCultureName))
	{
		FInternationalization::Get().SetCurrentCulture(CurrentCultureName);
	}

	SlowTask.EnterProgressFrame(1, LOCTEXT("GeneratingCodeAction", "BindingClass Generator"));

	FBindingClassGenerator::Generator();

	SlowTask.EnterProgressFrame(1, LOCTEXT("GeneratingCodeAction", "BindingEnum Generator"));

	FBindingEnumGenerator::Generator();

	FGeneratorCore::EndGenerator();

	SlowTask.EnterProgressFrame(1, LOCTEXT("GeneratingCodeAction", "Garbage Collect"));

	CollectGarbage(RF_NoFlags, true);

	SlowTask.EnterProgressFrame(1, LOCTEXT("GeneratingCodeAction", "Compiler"));

	if (IsRunningCommandlet())
	{
		FCSharpCompiler::Get().ImmediatelyCompile(bForceCompileInterop);
	}
	else
	{
		FCSharpCompiler::Get().EnqueueTask([bForceCompileInterop]()
		{
			FCSharpCompiler::Get().ImmediatelyCompile(bForceCompileInterop);
		});
	}

	SlowTask.EnterProgressFrame(1, LOCTEXT("GeneratingCodeAction", "Completion"));

	FUnrealCSharpCoreModuleDelegates::OnEndGenerator.Broadcast();
}

#if UE_F_REFERENCER_FINDER_ALLOW_PARALLEL_COLLECTION
void FUnrealCSharpEditorModule::ApplySingleThreadedReferenceCollection()
{
#if DO_GUARD_SLOW
	if (!SingleThreadedReferenceCollectionScope.IsValid())
	{
		SingleThreadedReferenceCollectionScope = MakeUnique<TConsoleVariableScope<int32>>(
			TEXT("ref.AllowParallelCollection"), 0);
	}
#endif
}

void FUnrealCSharpEditorModule::RevertSingleThreadedReferenceCollection()
{
#if DO_GUARD_SLOW
	SingleThreadedReferenceCollectionScope.Reset();
#endif
}
#endif

void FUnrealCSharpEditorModule::RegisterMenus()
{
	// Owner will be used for cleanup in call to UToolMenus::UnregisterOwner
	FToolMenuOwnerScoped OwnerScoped(this);

	if (UnrealCSharpPlayToolBar.IsValid())
	{
		UnrealCSharpPlayToolBar->Initialize();
	}

	if (UnrealCSharpBlueprintToolBar.IsValid())
	{
		UnrealCSharpBlueprintToolBar->Initialize();
	}
}

void FUnrealCSharpEditorModule::UpdatePackagingSettings()
{
	const auto PublishDirectory = FUnrealCSharpFunctionLibrary::GetPublishDirectory();

	if (const auto ProjectPackagingSettings = FUnrealCSharpFunctionLibrary::GetMutableDefaultSafe<
		UProjectPackagingSettings>())
	{
		bool bIsExisted{};

		for (const auto& [Path] : ProjectPackagingSettings->DirectoriesToAlwaysStageAsUFS)
		{
			if (Path == PublishDirectory)
			{
				bIsExisted = true;

				break;
			}
		}

		if (!bIsExisted)
		{
			ProjectPackagingSettings->DirectoriesToAlwaysStageAsUFS.Add({PublishDirectory});

			ProjectPackagingSettings->TryUpdateDefaultConfigFile();
		}
	}
}

void FUnrealCSharpEditorModule::Generator(const FString& InPlatformName, const bool bForceCompileInterop)
{
	if (IsRunningCommandlet())
	{
		GeneratorInternal(InPlatformName, bForceCompileInterop, false);

		return;
	}

	static bool bIsGeneratorScheduled = false;

	if (bIsGeneratorScheduled)
	{
		return;
	}

	bIsGeneratorScheduled = true;

	{
		const auto ScriptDomainType = FUnrealCSharpFunctionLibrary::GetScriptDomainType(InPlatformName);

		FScriptDomainTypeScope ScriptDomainTypeScope(ScriptDomainType);

		FSolutionGenerator::Generator();
	}

	FCSharpCompiler::Get().EnqueueTask(
		FCodeAnalysis::MakeCodeAnalysisTask({}, [InPlatformName, bForceCompileInterop]()
		{
			GeneratorInternal(InPlatformName, bForceCompileInterop, true);

			bIsGeneratorScheduled = false;
		}));
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FUnrealCSharpEditorModule, UnrealCSharpEditor)
