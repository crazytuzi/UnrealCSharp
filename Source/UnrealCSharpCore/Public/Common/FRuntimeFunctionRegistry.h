#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectKey.h"

class UFunction;

#if WITH_EDITOR
class UNREALCSHARPCORE_API FRuntimeFunctionRegistry
{
public:
	static void Add(UFunction* InFunction);

	static bool Contains(const UFunction* InFunction);

	static void Empty();

private:
	static TSet<FObjectKey> Functions;
};
#endif
