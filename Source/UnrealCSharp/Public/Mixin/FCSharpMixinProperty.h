#pragma once

#include "CoreMinimal.h"
#include "Mixin/FCSharpMixinMember.h"

class FMethodReflection;
class FPropertyReflection;
class UFunction;

class UNREALCSHARP_API FCSharpMixinProperty final : public FCSharpMixinMember
{
public:
	using Super = FCSharpMixinMember;

	FCSharpMixinProperty(FClassReflection* InClassReflection, UClass* InOwnerClass, FPropertyReflection* InProperty,
	                     bool bInIsSetter);

	virtual ECSharpMixinMemberType GetType() const override;

	virtual const FReflection* GetReflection() const override;

	virtual bool IsPure() const override;

	virtual UFunction* MakeFunction(const FName& InBaseName) const override;

	virtual TUniquePtr<FMethodReflection> MakeAccessorMethod() const override;

public:
	FPropertyReflection* Property{};

	bool bIsSetter{};
};
