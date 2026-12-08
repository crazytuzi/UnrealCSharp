#pragma once

#include "CoreMinimal.h"
#include "KismetCompilerMisc.h"

class FKCHandler_CSharpMember final : public FNodeHandlingFunctor
{
public:
	explicit FKCHandler_CSharpMember(FKismetCompilerContext& InCompilerContext);

public:
	virtual void Compile(FKismetFunctionContext& Context, UEdGraphNode* Node) override;

	virtual void RegisterNets(FKismetFunctionContext& Context, UEdGraphNode* Node) override;
};
