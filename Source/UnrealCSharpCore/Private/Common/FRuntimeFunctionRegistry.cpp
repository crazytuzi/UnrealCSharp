#include "Common/FRuntimeFunctionRegistry.h"
#include "UObject/Class.h"

#if WITH_EDITOR
TSet<FObjectKey> FRuntimeFunctionRegistry::Functions;

void FRuntimeFunctionRegistry::Add(UFunction* InFunction)
{
	if (InFunction != nullptr)
	{
		Functions.Add(FObjectKey(InFunction));
	}
}

bool FRuntimeFunctionRegistry::Contains(const UFunction* InFunction)
{
	return InFunction != nullptr && Functions.Contains(FObjectKey(InFunction));
}

void FRuntimeFunctionRegistry::Empty()
{
	Functions.Empty();
}
#endif
