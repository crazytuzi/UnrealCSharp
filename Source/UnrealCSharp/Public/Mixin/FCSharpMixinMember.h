#pragma once

#include "CoreMinimal.h"
#include "Mixin/ECSharpMixinMemberType.h"

class FReflection;
class FMethodReflection;
class FClassReflection;
class UFunction;
class UClass;

class UNREALCSHARP_API FCSharpMixinMember
{
protected:
	FCSharpMixinMember(FClassReflection* InClassReflection, UClass* InOwnerClass);

public:
	virtual ~FCSharpMixinMember() = default;

	virtual ECSharpMixinMemberType GetType() const = 0;

	virtual bool IsValid() const;

	virtual const FReflection* GetReflection() const = 0;

	virtual int32 GetParamCount() const;

	virtual bool IsPure() const = 0;

	virtual UFunction* MakeFunction(const FName& InBaseName) const = 0;

	virtual TUniquePtr<FMethodReflection> MakeAccessorMethod() const = 0;

	FString GetMemberName() const;

	FClassReflection* GetClassReflection() const;

	UClass* GetOwnerClass() const;

protected:
	FClassReflection* ClassReflection{};

	UClass* OwnerClass{};
};
