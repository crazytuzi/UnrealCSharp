#include "Mixin/FKCHandler_CSharpMember.h"
#include "EdGraphSchema_K2.h"
#include "EdGraphUtilities.h"
#include "KismetCastingUtils.h"
#include "KismetCompiledFunctionContext.h"
#include "KismetCompiler.h"
#include "Mixin/FCSharpMixinCompilerLibrary.h"
#include "Mixin/K2Node_CSharpMember.h"
#include "UEVersion.h"

#define LOCTEXT_NAMESPACE "FKCHandler_CSharpMember"

FKCHandler_CSharpMember::FKCHandler_CSharpMember(FKismetCompilerContext& InCompilerContext) :
	FNodeHandlingFunctor(InCompilerContext)
{
}

void FKCHandler_CSharpMember::Compile(FKismetFunctionContext& Context, UEdGraphNode* Node)
{
	const auto Member = CastChecked<UK2Node_CSharpMember>(Node);

	const auto Function = Member->GetFunction();

	const auto TargetPin = Member->GetTargetPin();

	if (Function == nullptr)
	{
		CompilerContext.MessageLog.Error(*LOCTEXT("LibraryFunctionMissing",
		                                          "@@ could not find the UCSharpMixinFunctionLibrary entry function").
		                                 ToString(), Node);
	}
	else if (TargetPin == nullptr)
	{
		CompilerContext.MessageLog.Error(*LOCTEXT("TargetPinMissing", "@@ is missing its Target pin").ToString(),
		                                 Node);
	}
	else if (FCSharpMixinCompilerLibrary::IsLinkedToInterface(TargetPin))
	{
		CompilerContext.MessageLog.Error(*LOCTEXT("InterfaceTarget",
		                                          "@@ cannot be connected to an interface pin directly, cast it to an object first")
		                                 .ToString(),
		                                 TargetPin);
	}
	else
	{
		if (const auto BPTerminal = Context.NetMap.Find(FEdGraphUtilities::GetNetFromPin(TargetPin)))
		{
			TArray<FBPTerminal*> BPTerminals;

			BPTerminals.Add(*BPTerminal);

			BPTerminals.Add(FCSharpMixinCompilerLibrary::MakeLiteralBPTerminal(
				Context, Node, UEdGraphSchema_K2::PC_Name, Member->MemberName.ToString()));

			BPTerminals.Add(FCSharpMixinCompilerLibrary::MakeLiteralBPTerminal(
				Context, Node, UEdGraphSchema_K2::PC_Int, LexToString(Member->ParamCount)));

			BPTerminals.Add(FCSharpMixinCompilerLibrary::MakeLiteralBPTerminal(
				Context, Node, UEdGraphSchema_K2::PC_Int, LexToString(Member->FunctionHash)));

			TArray<UEdGraphPin*> ParameterPins;

			Member->GetParameterPins(ParameterPins);

			const auto bHasReturnValue = ParameterPins.ContainsByPredicate([](const UEdGraphPin* InPin)
			{
				return InPin->Direction == EGPD_Output;
			});

			BPTerminals.Add(FCSharpMixinCompilerLibrary::MakeLiteralBPTerminal(
				Context, Node, UEdGraphSchema_K2::PC_Boolean, bHasReturnValue ? TEXT("true") : TEXT("false")));

			auto bHasError = false;

			for (const auto ParameterPin : ParameterPins)
			{
				if (const auto FoundParameterBPTerminal = Context.NetMap.Find(
					FEdGraphUtilities::GetNetFromPin(ParameterPin)))
				{
					auto ParameterBPTerminal = *FoundParameterBPTerminal;

					if (ParameterPin->Direction == EGPD_Input)
					{
						if (FCSharpMixinCompilerLibrary::IsLinkedToInterface(ParameterPin))
						{
							CompilerContext.MessageLog.Error(*LOCTEXT("InterfaceParam",
							                                          "@@ cannot be connected to an interface pin directly, cast it to an object first")
							                                 .ToString(), ParameterPin);

							bHasError = true;
						}

						FBPTerminal* ResultBPTerminal{};

#if UE_INSERT_IMPLICIT_CAST_STATEMENT_F_BP_TERMINAL
						ResultBPTerminal = UE::KismetCompiler::CastingUtils::InsertImplicitCastStatement(
							Context, ParameterPin, ParameterBPTerminal);
#else
						if (const auto Result = UE::KismetCompiler::CastingUtils::InsertImplicitCastStatement(
							Context, ParameterPin, ParameterBPTerminal))
						{
							ResultBPTerminal = Result->Key;
						}
#endif

						if (ResultBPTerminal != nullptr)
						{
							if (ParameterPin->PinType.bIsReference)
							{
								CompilerContext.MessageLog.Error(
									*LOCTEXT("RefImplicitCast",
									         "Reference parameter @@ does not support float/double conversion, use same-precision variable")
									.ToString(),
									ParameterPin);

								bHasError = true;
							}

							ParameterBPTerminal = ResultBPTerminal;
						}

						if (ParameterPin->PinType.bIsReference && !ParameterBPTerminal->IsTermWritable())
						{
							CompilerContext.MessageLog.Error(*LOCTEXT("RefReadOnly",
							                                          "Cannot pass a read-only variable to reference parameter @@")
							                                 .ToString(), ParameterPin);

							bHasError = true;
						}

						ParameterBPTerminal = FCSharpMixinCompilerLibrary::MakeArgumentBPTerminal(
							Context, Node, ParameterPin, ParameterBPTerminal);
					}

					BPTerminals.Add(ParameterBPTerminal);
				}
				else
				{
					CompilerContext.MessageLog.Error(*LOCTEXT("TermMissing",
					                                          "Failed to resolve the value passed into @@").ToString(),
					                                 ParameterPin);

					bHasError = true;
				}
			}

			if (!bHasError)
			{
				auto& Statement = Context.AppendStatementForNode(Node);

				Statement.Type = KCST_CallFunction;

				Statement.FunctionToCall = Function;

				Statement.FunctionContext = nullptr;

				Statement.LHS = nullptr;

				Statement.RHS = MoveTemp(BPTerminals);

				if (!Member->IsNodePure())
				{
					GenerateSimpleThenGoto(Context, *Node);
				}
			}
		}
		else
		{
			CompilerContext.MessageLog.Error(*LOCTEXT("TargetTermMissing",
			                                          "Failed to resolve the Target of @@").ToString(), TargetPin);
		}
	}
}

void FKCHandler_CSharpMember::RegisterNets(FKismetFunctionContext& Context, UEdGraphNode* Node)
{
	const auto Member = CastChecked<UK2Node_CSharpMember>(Node);

	const auto Schema = CompilerContext.GetSchema();

	const auto TargetPin = Member->GetTargetPin();

	for (const auto Pin : Node->Pins)
	{
		if (Pin == nullptr || Pin->bOrphanedPin || Schema->IsExecPin(*Pin))
		{
			continue;
		}

		if (Pin == TargetPin)
		{
			Member->MakeBPTerminal(Context, Pin);

			continue;
		}

		if (Pin->Direction == EGPD_Input)
		{
			if (Pin->LinkedTo.IsEmpty())
			{
				RegisterLiteral(Context, Pin);
			}
		}
		else
		{
			const auto BPTerminal = Context.CreateLocalTerminalFromPinAutoChooseScope(
				Pin, Context.NetNameMap->MakeValidName(Pin));

			Context.NetMap.Add(Pin, BPTerminal);
		}
	}
}

#undef LOCTEXT_NAMESPACE
