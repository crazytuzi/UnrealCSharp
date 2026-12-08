#pragma once

#include "CoreMinimal.h"
#include "Mixin/FCSharpMixinMember.h"

class FMethodReflection;
class UFunction;

class UNREALCSHARP_API FCSharpMixinFunction final : public FCSharpMixinMember
{
public:
	using Super = FCSharpMixinMember;

	FCSharpMixinFunction(FClassReflection* InClassReflection, UClass* InOwnerClass, FMethodReflection* InMethod);

	virtual ECSharpMixinMemberType GetType() const override;

	virtual const FReflection* GetReflection() const override;

	virtual int32 GetParamCount() const override;

	virtual bool IsPure() const override;

	virtual UFunction* MakeFunction(const FName& InBaseName) const override;

	virtual TUniquePtr<FMethodReflection> MakeAccessorMethod() const override;

public:
	FMethodReflection* Method{};
};
