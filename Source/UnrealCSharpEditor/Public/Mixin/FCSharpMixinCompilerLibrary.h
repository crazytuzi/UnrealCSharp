#pragma once

#include "CoreMinimal.h"
#include "KismetCompilerMisc.h"

struct FKismetFunctionContext;

class FCSharpMixinCompilerLibrary
{
public:
	static FBPTerminal* MakeLiteralBPTerminal(FKismetFunctionContext& InContext, UEdGraphNode* InNode,
	                                          const FName& InCategory, const FString& InValue);

	static bool IsLinkedToInterface(const UEdGraphPin* InPin);

	static FBPTerminal* MakeArgumentBPTerminal(FKismetFunctionContext& InContext, UEdGraphNode* InNode,
	                                           UEdGraphPin* InPin, FBPTerminal* InBPTerminal);
};
