#pragma once

#include "CoreMinimal.h"
#include "Reflection/Function/FCSharpMixinDescriptor.h"
#include "UObject/Script.h"

struct FFrame;
class UFunction;
class UClass;
class FCSharpMixinMember;
class FMethodReflection;

class FCSharpMixinFunctionRegistry
{
private:
	FCSharpMixinFunctionRegistry();

public:
	static FCSharpMixinFunctionRegistry& Get();

public:
	FCSharpMixinDescriptor* AddDescriptor(UFunction* InFunction, TUniquePtr<FCSharpMixinDescriptor>&& InDescriptor);

	FCSharpMixinDescriptor* FindDescriptor(UFunction* InFunction) const;

	void Reset();

	void Deinitialize();

	static void exec(UObject* InContext, FFrame& InStack, RESULT_DECL);

private:
	void OnPostGarbageCollect();

	void OnUnrealCSharpModuleInActive();

	void DestroyFunctions();

private:
	void RegisterFunctions();

	void Register(UClass* InClass);

	void RegisterMember(UClass* InClass, const FCSharpMixinMember& InMember);

	void RegisterMemberFunction(UClass* InClass, const FCSharpMixinMember& InMember, UFunction* InFunction,
	                            TUniquePtr<FMethodReflection>&& InAccessorMethod);

	bool RegisterExecFunction(UClass* InClass, UFunction* InFunction) const;

	static void UnregisterExecFunction(UClass* InClass, UFunction* InFunction);

	static void RestoreFunctionName(UClass* InClass, UFunction* InFunction, const FName& InName);

	UFunction* GetOrCreateFunction(UClass* InClass, const FCSharpMixinMember& InMember, const FName& InName);

private:
	static FCSharpMixinFunctionRegistry Registry;

	TMap<TWeakObjectPtr<UFunction>, TUniquePtr<FCSharpMixinDescriptor>> MixinDescriptors;

	TSet<TWeakObjectPtr<UFunction>> OwnedFunctions;

	FDelegateHandle OnEndGeneratorDelegateHandle;

	FDelegateHandle OnEndDynamicGeneratorDelegateHandle;

	FDelegateHandle OnUnrealCSharpModuleActiveDelegateHandle;

	FDelegateHandle OnUnrealCSharpModuleInActiveDelegateHandle;

	FDelegateHandle OnModuleShutdownDelegateHandle;

	FDelegateHandle OnPostGarbageCollectDelegateHandle;

	FDelegateHandle OnPreExitDelegateHandle;
};
