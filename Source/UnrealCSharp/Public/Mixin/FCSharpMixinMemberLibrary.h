#pragma once

#include "CoreMinimal.h"
#include "Mixin/FCSharpMixinFunction.h"
#include "Mixin/FCSharpMixinMember.h"
#include "Mixin/FCSharpMixinProperty.h"

class FProperty;
class UFunction;
class FPropertyReflection;
class FMethodReflection;
class FClassReflection;

class UNREALCSHARP_API FCSharpMixinMemberLibrary
{
public:
	static bool IsScriptDomainInitialized();

	static bool IsRuntimeAvailable();

public:
	static bool IsBlueprintCallable(const FMethodReflection* InMethod);

	static bool IsBlueprintPure(const FMethodReflection* InMethod);

	static bool IsBlueprintReadable(const FPropertyReflection* InProperty);

	static bool IsBlueprintWritable(const FPropertyReflection* InProperty);

public:
	static FClassReflection* GetOverrideClassReflection(UClass* InClass);

public:
	static TUniquePtr<FCSharpMixinMember> FindMember(FClassReflection* InClassReflection, UClass* InOwnerClass,
	                                                 ECSharpMixinMemberType InType, const FName& InName,
	                                                 int32 InParamCount);

	static TUniquePtr<FCSharpMixinProperty> FindProperty(UClass* InClass, ECSharpMixinMemberType InType,
	                                                     const FName& InName);

	static TUniquePtr<FCSharpMixinFunction> FindFunction(UClass* InClass, const FName& InName, int32 InParamCount);

	static void ForEachBlueprintMember(FClassReflection* InClassReflection, UClass* InOwnerClass,
	                                   const TFunctionRef<void(const FCSharpMixinMember&)>& InFunction);

public:
	static UFunction* MakeFunction(const FCSharpMixinFunction& InFunction, const FName& InBaseName);

	static UFunction* MakeFunction(const FCSharpMixinProperty& InProperty, const FName& InBaseName);

	static void DestroyFunction(UFunction* InFunction);

	static uint32 GetFunctionHash(const UFunction* InFunction);

	static uint32 GetFunctionLayoutHash(const UFunction* InFunction);

	static TUniquePtr<FMethodReflection> MakeAccessorMethod(const FCSharpMixinProperty& InProperty);

private:
	static UFunction* MakeFunction(UClass* InOwnerClass, const FName& InBaseName, FReflection* InReflection,
	                               const TFunctionRef<bool(UFunction*)>& InAddParams);

	static bool AddParam(UFunction* InFunction, FClassReflection* InType, const FName& InName, EPropertyFlags InFlags);

	static UFunction* FinishFunction(UFunction* InFunction, FReflection* InReflection, bool bInSucceeded);

	static uint32 GetPropertyTypeHash(const FProperty* InProperty);

	static bool IsVoidReturn(const FClassReflection* InReturn);

	static TUniquePtr<FCSharpMixinProperty> FindProperty(
		FClassReflection* InClassReflection, UClass* InOwnerClass, bool bIsSetter, const FName& InName);

	static TUniquePtr<FCSharpMixinFunction> FindFunction(
		FClassReflection* InClassReflection, UClass* InOwnerClass, const FName& InName, int32 InParamCount);
};
