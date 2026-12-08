#include "Mixin/FCSharpMixinCompilerLibrary.h"
#include "EdGraphSchema_K2.h"
#include "KismetCompiledFunctionContext.h"

FBPTerminal* FCSharpMixinCompilerLibrary::MakeLiteralBPTerminal(FKismetFunctionContext& InContext, UEdGraphNode* InNode,
                                                                const FName& InCategory, const FString& InValue)
{
	const auto BPTerminal = InContext.CreateLocalTerminal(TS_Literal);

	BPTerminal->bIsLiteral = true;

	BPTerminal->Type.PinCategory = InCategory;

	BPTerminal->Name = InValue;

	BPTerminal->Source = InNode;

	return BPTerminal;
}

bool FCSharpMixinCompilerLibrary::IsLinkedToInterface(const UEdGraphPin* InPin)
{
	return InPin != nullptr && InPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Object &&
		InPin->LinkedTo.Num() > 0 && InPin->LinkedTo[0] != nullptr &&
		InPin->LinkedTo[0]->PinType.PinCategory == UEdGraphSchema_K2::PC_Interface;
}

FBPTerminal* FCSharpMixinCompilerLibrary::MakeArgumentBPTerminal(FKismetFunctionContext& InContext,
                                                                 UEdGraphNode* InNode,
                                                                 UEdGraphPin* InPin, FBPTerminal* InBPTerminal)
{
	auto BPTerminal = InBPTerminal;

	if (InPin != nullptr && InBPTerminal != nullptr && !InPin->PinType.bIsReference)
	{
		BPTerminal = InContext.CreateLocalTerminalFromPinAutoChooseScope(
			InPin, InContext.NetNameMap->MakeValidName(InPin));

		auto& Statement = InContext.AppendStatementForNode(InNode);

		Statement.Type = KCST_Assignment;

		Statement.LHS = BPTerminal;

		Statement.RHS.Add(InBPTerminal);
	}

	return BPTerminal;
}
