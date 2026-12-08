#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraphNode.h"
#include "KismetCompilerMisc.h"

class FKCHandler_CreateCSharpDelegate final : public FNodeHandlingFunctor
{
public:
	using FNodeHandlingFunctor::FNodeHandlingFunctor;

public:
	virtual void RegisterNets(FKismetFunctionContext& Context, UEdGraphNode* Node) override;

	virtual void Compile(FKismetFunctionContext& Context, UEdGraphNode* Node) override;

private:
	TMap<UEdGraphNode*, FBPTerminal*> DelegateBPTerminals;
};
