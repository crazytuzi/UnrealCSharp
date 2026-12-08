#pragma once

#include "CoreMinimal.h"
#include "Mixin/ECSharpMixinMemberType.h"
#include "CSharpMixinDelegate.generated.h"

UCLASS(Transient)
class UNREALCSHARP_API UCSharpMixinDelegate : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void Invoke();

	virtual void ProcessEvent(UFunction* Function, void* Parms) override;

public:
	static FName GetInvokeFunctionName();

	static UCSharpMixinDelegate* GetOrCreate(UObject* InTarget, ECSharpMixinMemberType InType,
	                                         const FName& InName, int32 InParamCount,
	                                         uint32 InFunctionHash, uint32 InLayoutHash);

public:
	TWeakObjectPtr<UObject> Target;

	ECSharpMixinMemberType Type{ECSharpMixinMemberType::Function};

	FName Name;

	int32 ParamCount{};

	uint32 FunctionHash{};

	uint32 LayoutHash{};
};
