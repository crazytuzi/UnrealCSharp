#include "Mixin/FCSharpMixinEditorListener.h"
#include "BlueprintActionDatabase.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "ScopedTransaction.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectIterator.h"
#include "Delegate/FUnrealCSharpCoreModuleDelegates.h"
#include "Mixin/FCSharpMixinEditorLibrary.h"
#include "Mixin/FCSharpMixinMemberLibrary.h"
#include "Mixin/K2Node_CallCSharpFunction.h"
#include "Mixin/K2Node_CSharpMember.h"
#include "Mixin/K2Node_CSharpProperty.h"
#include "Mixin/K2Node_CreateCSharpDelegate.h"
#include "Reflection/FClassReflection.h"
#include "UnrealCSharpCore.h"
#include "FCSharpCompiler.h"
#include "UEVersion.h"

#define LOCTEXT_NAMESPACE "FCSharpMixinEditorListener"

FCSharpMixinEditorListener::FCSharpMixinEditorListener()
{
	OnCompileDelegateHandle = FUnrealCSharpCoreModuleDelegates::OnCompile.AddRaw(
		this, &FCSharpMixinEditorListener::OnCompile);

	OnUnrealCSharpCoreModuleActiveDelegateHandle =
		FUnrealCSharpCoreModuleDelegates::OnUnrealCSharpCoreModuleActive.AddRaw(
			this, &FCSharpMixinEditorListener::OnUnrealCSharpCoreModuleActive);

	OnAssetLoadedDelegateHandle = FCoreUObjectDelegates::OnAssetLoaded.AddRaw(
		this, &FCSharpMixinEditorListener::OnAssetLoaded);

	OnEndPIEDelegateHandle = FEditorDelegates::EndPIE.AddRaw(
		this, &FCSharpMixinEditorListener::OnEndPIE);

	if (GEditor != nullptr)
	{
		RegisterBlueprintPreCompile();
	}
	else
	{
#if UE_F_CORE_DELEGATES_GET_ON_POST_ENGINE_INIT
		OnPostEngineInitDelegateHandle = FCoreDelegates::GetOnPostEngineInit().AddRaw(
			this, &FCSharpMixinEditorListener::OnPostEngineInit);
#else
		OnPostEngineInitDelegateHandle = FCoreDelegates::OnPostEngineInit.AddRaw(
			this, &FCSharpMixinEditorListener::OnPostEngineInit);
#endif
	}
}

FCSharpMixinEditorListener::~FCSharpMixinEditorListener()
{
	if (RefreshTickHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(RefreshTickHandle);

		RefreshTickHandle.Reset();
	}

	if (OnEndPIEDelegateHandle.IsValid())
	{
		FEditorDelegates::EndPIE.Remove(OnEndPIEDelegateHandle);

		OnEndPIEDelegateHandle.Reset();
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

	UnregisterBlueprintPreCompile();

	if (OnAssetLoadedDelegateHandle.IsValid())
	{
		FCoreUObjectDelegates::OnAssetLoaded.Remove(OnAssetLoadedDelegateHandle);

		OnAssetLoadedDelegateHandle.Reset();
	}

	if (OnUnrealCSharpCoreModuleActiveDelegateHandle.IsValid())
	{
		FUnrealCSharpCoreModuleDelegates::OnUnrealCSharpCoreModuleActive.Remove(
			OnUnrealCSharpCoreModuleActiveDelegateHandle);

		OnUnrealCSharpCoreModuleActiveDelegateHandle.Reset();
	}

	if (OnCompileDelegateHandle.IsValid())
	{
		FUnrealCSharpCoreModuleDelegates::OnCompile.Remove(OnCompileDelegateHandle);

		OnCompileDelegateHandle.Reset();
	}

	OverrideClassPaths.Reset();
}

void FCSharpMixinEditorListener::OnCompile(const bool bSucceeded)
{
	if (bSucceeded)
	{
		RequestRefresh(true);
	}
}

void FCSharpMixinEditorListener::OnUnrealCSharpCoreModuleActive()
{
	RequestRefresh(true);
}

void FCSharpMixinEditorListener::OnAssetLoaded(UObject* InObject)
{
	if (const auto Blueprint = Cast<UBlueprint>(InObject);
		Blueprint != nullptr && Blueprint->GeneratedClass != nullptr &&
		OverrideClassPaths.Contains(Blueprint->GeneratedClass->GetPathName()))
	{
		RequestRefresh(true);
	}
}

void FCSharpMixinEditorListener::OnBlueprintPreCompile(UBlueprint* InBlueprint)
{
	if (InBlueprint != nullptr && !InBlueprint->bIsRegeneratingOnLoad && !GIsPlayInEditorWorld)
	{
		RefreshNodesInBlueprint(InBlueprint);
	}
}

void FCSharpMixinEditorListener::OnPostEngineInit()
{
	if (OnPostEngineInitDelegateHandle.IsValid())
	{
#if UE_F_CORE_DELEGATES_GET_ON_POST_ENGINE_INIT
		FCoreDelegates::GetOnPostEngineInit().Remove(OnPostEngineInitDelegateHandle);
#else
		FCoreDelegates::OnPostEngineInit.Remove(OnPostEngineInitDelegateHandle);
#endif

		OnPostEngineInitDelegateHandle.Reset();
	}

	RegisterBlueprintPreCompile();

	if (bPendingFullRefresh)
	{
		RequestRefresh(bPendingFullRefresh);
	}
}

void FCSharpMixinEditorListener::OnEndPIE(bool)
{
	if (bPendingFullRefresh)
	{
		RequestRefresh(bPendingFullRefresh);
	}
}

void FCSharpMixinEditorListener::RegisterBlueprintPreCompile()
{
	if (GEditor != nullptr && !OnBlueprintPreCompileDelegateHandle.IsValid())
	{
		OnBlueprintPreCompileDelegateHandle = GEditor->OnBlueprintPreCompile().AddRaw(
			this, &FCSharpMixinEditorListener::OnBlueprintPreCompile);
	}
}

void FCSharpMixinEditorListener::UnregisterBlueprintPreCompile()
{
	if (OnBlueprintPreCompileDelegateHandle.IsValid())
	{
		if (GEditor != nullptr)
		{
			GEditor->OnBlueprintPreCompile().Remove(OnBlueprintPreCompileDelegateHandle);
		}

		OnBlueprintPreCompileDelegateHandle.Reset();
	}
}

void FCSharpMixinEditorListener::RequestRefresh(const bool bFullRefresh)
{
	bPendingFullRefresh |= bFullRefresh;

	if (!RefreshTickHandle.IsValid())
	{
		RefreshTickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](float)
		{
			RefreshTickHandle.Reset();

			Refresh();

			return false;
		}));
	}
}

void FCSharpMixinEditorListener::Refresh()
{
	if (GEditor != nullptr && !GIsPlayInEditorWorld)
	{
		const auto bFullRefresh = bPendingFullRefresh;

		bPendingFullRefresh = false;

		if (auto& CoreModule = FUnrealCSharpCoreModule::Get(); CoreModule.IsOutdated())
		{
			if (FCSharpCompiler::Get().IsCompiling())
			{
				RequestRefresh(bFullRefresh);
			}
			else
			{
				bPendingFullRefresh = true;
			}
		}
		else if (CoreModule.IsLoaded())
		{
			if (bFullRefresh)
			{
				if (FCSharpMixinMemberLibrary::IsScriptDomainInitialized())
				{
					RefreshOverrideClassPaths();

					if (const auto ActionDatabase = FBlueprintActionDatabase::TryGet())
					{
						ActionDatabase->RefreshClassActions(UK2Node_CallCSharpFunction::StaticClass());

						ActionDatabase->RefreshClassActions(UK2Node_CSharpProperty::StaticClass());

						ActionDatabase->RefreshClassActions(UK2Node_CreateCSharpDelegate::StaticClass());
					}
				}
				else
				{
					bPendingFullRefresh = true;
				}
			}

			RefreshAllNodes();
		}
		else
		{
			bPendingFullRefresh = bFullRefresh;
		}
	}
}

void FCSharpMixinEditorListener::RefreshOverrideClassPaths()
{
	if (FCSharpMixinMemberLibrary::IsScriptDomainInitialized())
	{
		TSet<FString> Paths;

		FCSharpMixinEditorLibrary::ForEachOverrideClassReflection([&Paths](FClassReflection* InClassReflection)
		{
			Paths.Add(InClassReflection->GetPathName());
		});

		OverrideClassPaths = MoveTemp(Paths);
	}
}

void FCSharpMixinEditorListener::RefreshAllNodes()
{
	if (!GIsPlayInEditorWorld && !IsRunningCommandlet())
	{
		TSet<UBlueprint*> Blueprints;

		FScopedTransaction ScopedTransaction(LOCTEXT("RefreshMixinNodes", "Refresh C# Mixin Nodes"));

		for (TObjectIterator<UK2Node_CSharpMember> Iterator; Iterator; ++Iterator)
		{
			if (const auto Node = *Iterator; IsValid(Node) && !Node->IsTemplate() && Node->GetGraph() != nullptr)
			{
				if (const auto Blueprint = FBlueprintEditorUtils::FindBlueprintForNode(Node);
					Blueprint != nullptr && !Blueprint->bBeingCompiled)
				{
					Node->Modify(false);

					if (!Blueprints.Contains(Blueprint))
					{
						Blueprint->Modify(false);
					}

					if (Node->RefreshNodeInfo())
					{
						ReconstructNode(Node);

						Blueprints.Add(Blueprint);
					}
				}
			}
		}

		if (!Blueprints.IsEmpty())
		{
			for (const auto Blueprint : Blueprints)
			{
				FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
			}
		}
		else
		{
			ScopedTransaction.Cancel();
		}
	}
}

void FCSharpMixinEditorListener::RefreshNodesInBlueprint(UBlueprint* InBlueprint)
{
	TArray<UK2Node_CSharpMember*> Nodes;

	FBlueprintEditorUtils::GetAllNodesOfClass<UK2Node_CSharpMember>(InBlueprint, Nodes);

	for (const auto Node : Nodes)
	{
		if (IsValid(Node) && !Node->IsTemplate() && Node->GetGraph() != nullptr && Node->RefreshNodeInfo())
		{
			ReconstructNode(Node);
		}
	}
}

void FCSharpMixinEditorListener::ReconstructNode(UK2Node_CSharpMember* InNode)
{
	const auto bDisableOrphanPinSaving = InNode->bDisableOrphanPinSaving;

	InNode->bDisableOrphanPinSaving = true;

	InNode->ReconstructNode();

	InNode->bDisableOrphanPinSaving = bDisableOrphanPinSaving;

	InNode->ClearCompilerMessage();
}

#undef LOCTEXT_NAMESPACE
