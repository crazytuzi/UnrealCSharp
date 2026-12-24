#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"

class UBlueprint;
class UObject;
class UK2Node_CSharpMember;

class FCSharpMixinEditorListener
{
public:
	FCSharpMixinEditorListener();

	~FCSharpMixinEditorListener();

	FCSharpMixinEditorListener(const FCSharpMixinEditorListener&) = delete;

	FCSharpMixinEditorListener& operator=(const FCSharpMixinEditorListener&) = delete;

private:
	void OnCompile(bool bSucceeded);

	void OnUnrealCSharpCoreModuleActive();

	void OnAssetLoaded(UObject* InObject);

	void OnBlueprintPreCompile(UBlueprint* InBlueprint);

	void OnPostEngineInit();

	void OnEndPIE(bool bIsSimulating);

private:
	void RegisterBlueprintPreCompile();

	void UnregisterBlueprintPreCompile();

	void RequestRefresh(bool bFullRefresh);

	void Refresh();

	void RefreshOverrideClassPaths();

	void RefreshAllNodes();

	static void RefreshNodesInBlueprint(UBlueprint* InBlueprint);

	static void ReconstructNode(UK2Node_CSharpMember* InNode);

private:
	FDelegateHandle OnCompileDelegateHandle;

	FDelegateHandle OnUnrealCSharpCoreModuleActiveDelegateHandle;

	FDelegateHandle OnAssetLoadedDelegateHandle;

	FDelegateHandle OnBlueprintPreCompileDelegateHandle;

	FDelegateHandle OnPostEngineInitDelegateHandle;

	FDelegateHandle OnEndPIEDelegateHandle;

	FTSTicker::FDelegateHandle RefreshTickHandle;

	TSet<FString> OverrideClassPaths;

	bool bPendingFullRefresh{};
};
