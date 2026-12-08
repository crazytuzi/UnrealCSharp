#pragma once

#include "CoreMinimal.h"
#include "FManagedFunctionDescriptor.h"

class FProperty;
struct FFrame;
struct FOutParmRec;

class FCSharpMixinDescriptor final : public FManagedFunctionDescriptor
{
public:
	typedef FManagedFunctionDescriptor Super;

public:
	FCSharpMixinDescriptor(const FMethodReflection* InMethod, UFunction* InFunction,
	                       TUniquePtr<FMethodReflection>&& InAccessorMethod, bool bInNeedFreeFunction);

	virtual ~FCSharpMixinDescriptor() override;

public:
	void CallCSharp(UObject* InTarget, FFrame& InStack);

	void CallCSharp(UObject* InTarget, void* InParams);

	bool CallCSharp(UObject* InContext, FFrame& InStack, RESULT_DECL);

	uint32 GetFunctionHash() const;

	uint32 GetFunctionLayoutHash() const;

	static void SkipArguments(FFrame& InStack, int32 InParamCount, bool bHasReturnValue);

private:
	static void SkipExpression(FFrame& InStack);

	static FOutParmRec* FindOutParmRec(FOutParmRec* OutParam, const FProperty* OutProperty);

	static void DestroyReturnValue(const UFunction* InFunction, void* InReturnAddress);

	static void SkipReturnArgument(FFrame& InStack);

private:
	uint32 FunctionHash{};

	uint32 FunctionLayoutHash{};

	const FMethodReflection* Method{};

	TUniquePtr<FMethodReflection> AccessorMethod;

	bool bNeedFreeFunction{};
};
