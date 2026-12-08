#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Mixin/ECSharpMixinMemberType.h"
#include "CSharpMixinFunctionLibrary.generated.h"

struct FFrame;

UCLASS()
class UNREALCSHARP_API UCSharpMixinFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, CustomThunk, meta = (BlueprintInternalUseOnly = "true", Variadic))
	static void CallCSharpFunction(UObject* InTarget, FName InName, int32 InParamCount, int32 InFunctionHash,
	                               bool bHasReturnValue);

	UFUNCTION(BlueprintCallable, CustomThunk, meta = (BlueprintInternalUseOnly = "true", Variadic))
	static void GetCSharpProperty(UObject* InTarget, FName InName, int32 InParamCount, int32 InFunctionHash,
	                              bool bHasReturnValue);

	UFUNCTION(BlueprintCallable, CustomThunk, meta = (BlueprintInternalUseOnly = "true", Variadic))
	static void SetCSharpProperty(UObject* InTarget, FName InName, int32 InParamCount, int32 InFunctionHash,
	                              bool bHasReturnValue);

	UFUNCTION(BlueprintPure, meta = (BlueprintInternalUseOnly = "true"))
	static UObject* GetCSharpDelegate(UObject* InTarget, FName InName, int32 InParamCount, int32 InFunctionHash,
	                                  int32 InLayoutHash);

	DECLARE_FUNCTION(execCallCSharpFunction);

	DECLARE_FUNCTION(execGetCSharpProperty);

	DECLARE_FUNCTION(execSetCSharpProperty);

public:
	static UFunction* GetGetCallCSharpFunctionFunction();

	static UFunction* GetGetCSharpPropertyFunction();

	static UFunction* GetSetCSharpPropertyFunction();

	static UFunction* GetGetCSharpDelegateFunction();

private:
	static void CallCSharp(FFrame& Stack, ECSharpMixinMemberType InType);
};
