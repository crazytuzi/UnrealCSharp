#include "Mixin/FKCHandler_CreateCSharpDelegate.h"
#include "EdGraphSchema_K2.h"
#include "EdGraphUtilities.h"
#include "KismetCompiledFunctionContext.h"
#include "KismetCompiler.h"
#include "Engine/MemberReference.h"
#include "Kismet2/CompilerResultsLog.h"
#include "Mixin/CSharpMixinDelegate.h"
#include "Mixin/CSharpMixinFunctionLibrary.h"
#include "Mixin/FCSharpMixinCompilerLibrary.h"
#include "Mixin/FCSharpMixinMemberLibrary.h"
#include "Mixin/K2Node_CreateCSharpDelegate.h"

#define LOCTEXT_NAMESPACE "FKCHandler_CreateCSharpDelegate"

void FKCHandler_CreateCSharpDelegate::RegisterNets(FKismetFunctionContext& Context, UEdGraphNode* Node)
{
	const auto Delegate = CastChecked<UK2Node_CreateCSharpDelegate>(Node);

	Delegate->MakeBPTerminal(Context, Delegate->GetTargetPin());

	auto bValid = true;

	if (const auto DelegatePin = Delegate->GetDelegateOutPin())
	{
		if (const auto Function = Delegate->GetDelegateSignature(); Function == nullptr)
		{
			CompilerContext.MessageLog.Error(
				*LOCTEXT("NoDelegateFunction",
				         "Unable to determine the delegate signature of @@, is the Event pin connected?").ToString(),
				Delegate);

			bValid = false;
		}
		else if (FString Reason; !Delegate->IsCompatibleWithSignature(Function, &Reason))
		{
			CompilerContext.MessageLog.Error(*FString::Printf(TEXT("@@ %s"), *Reason), Delegate);

			bValid = false;
		}
		else if (const auto FunctionLayoutHash = Delegate->GetFunctionLayoutHash();
			FunctionLayoutHash != 0 &&
			FunctionLayoutHash != FCSharpMixinMemberLibrary::GetFunctionLayoutHash(Function))
		{
			CompilerContext.MessageLog.Error(
				*LOCTEXT("FunctionLayoutMismatch",
				         "@@ does not match the layout of the connected delegate (Blueprint Float maps to C# double)")
				.ToString(),
				Delegate);

			bValid = false;
		}
		else
		{
			const auto BPTerminal = Context.CreateLocalTerminalFromPinAutoChooseScope(
				DelegatePin, Context.NetNameMap->MakeValidName(DelegatePin));

			FMemberReference::FillSimpleMemberReference<UFunction>(Function,
			                                                       BPTerminal->Type.PinSubCategoryMemberReference);

			Context.NetMap.Add(DelegatePin, BPTerminal);
		}
	}

	if (bValid)
	{
		const auto DelegateBPTerminal = Context.CreateLocalTerminal();

		DelegateBPTerminal->Type.PinCategory = UEdGraphSchema_K2::PC_Object;

		DelegateBPTerminal->Type.PinSubCategoryObject = UCSharpMixinDelegate::StaticClass();

		DelegateBPTerminal->Name = Context.NetNameMap->MakeValidName(Node, TEXT("MixinDelegate"));

		DelegateBPTerminal->Source = Node;

		DelegateBPTerminals.Add(Node, DelegateBPTerminal);
	}
}

void FKCHandler_CreateCSharpDelegate::Compile(FKismetFunctionContext& Context, UEdGraphNode* Node)
{
	const auto Delegate = CastChecked<UK2Node_CreateCSharpDelegate>(Node);

	const auto Function = UCSharpMixinFunctionLibrary::GetGetCSharpDelegateFunction();

	const auto TargetPin = Delegate->GetTargetPin();

	const auto DelegatePin = Delegate->GetDelegateOutPin();

	const auto DelegateBPTerminal = DelegateBPTerminals.FindRef(Node);

	auto FunctionLayoutHash = Delegate->GetFunctionLayoutHash();

	if (FunctionLayoutHash == 0)
	{
		FunctionLayoutHash = FCSharpMixinMemberLibrary::GetFunctionLayoutHash(Delegate->GetDelegateSignature());
	}

	if (Function == nullptr || TargetPin == nullptr || DelegatePin == nullptr || DelegateBPTerminal == nullptr)
	{
		CompilerContext.MessageLog.Error(*LOCTEXT("Malformed", "@@ is malformed").ToString(), Node);
	}
	else if (FunctionLayoutHash == 0)
	{
		CompilerContext.MessageLog.Error(*LOCTEXT("LayoutHashMissing",
		                                          "Unable to resolve the C# signature layout of @@").ToString(),
		                                 Node);
	}
	else if (!TargetPin->LinkedTo.IsEmpty() && TargetPin->LinkedTo[0] != nullptr &&
		TargetPin->LinkedTo[0]->PinType.PinCategory == UEdGraphSchema_K2::PC_Interface)
	{
		CompilerContext.MessageLog.Error(
			*LOCTEXT("InterfaceTarget",
			         "@@ cannot be connected to an interface pin directly, cast it to an object first").ToString(),
			TargetPin);
	}
	else
	{
		const auto TargetBPTerminal = Context.NetMap.Find(FEdGraphUtilities::GetNetFromPin(TargetPin));

		const auto BPTerminal = Context.NetMap.Find(DelegatePin);

		if (TargetBPTerminal == nullptr || BPTerminal == nullptr)
		{
			CompilerContext.MessageLog.Error(*LOCTEXT("TermMissing", "Failed to resolve the terms of @@").ToString(),
			                                 Node);
		}
		else
		{
			auto& CallFunctionStatement = Context.AppendStatementForNode(Node);

			CallFunctionStatement.Type = KCST_CallFunction;

			CallFunctionStatement.FunctionToCall = Function;

			CallFunctionStatement.FunctionContext = nullptr;

			CallFunctionStatement.LHS = DelegateBPTerminal;

			CallFunctionStatement.RHS.Add(*TargetBPTerminal);

			CallFunctionStatement.RHS.Add(FCSharpMixinCompilerLibrary::MakeLiteralBPTerminal(Context, Node,
				UEdGraphSchema_K2::PC_Name, Delegate->MemberName.ToString()));

			CallFunctionStatement.RHS.Add(FCSharpMixinCompilerLibrary::MakeLiteralBPTerminal(Context, Node,
				UEdGraphSchema_K2::PC_Int, LexToString(Delegate->ParamCount)));

			CallFunctionStatement.RHS.Add(FCSharpMixinCompilerLibrary::MakeLiteralBPTerminal(Context, Node,
				UEdGraphSchema_K2::PC_Int, LexToString(Delegate->FunctionHash)));

			CallFunctionStatement.RHS.Add(FCSharpMixinCompilerLibrary::MakeLiteralBPTerminal(Context, Node,
				UEdGraphSchema_K2::PC_Int, LexToString(static_cast<int32>(FunctionLayoutHash))));

			auto& BindDelegateStatement = Context.AppendStatementForNode(Node);

			BindDelegateStatement.Type = KCST_BindDelegate;

			BindDelegateStatement.LHS = *BPTerminal;

			BindDelegateStatement.RHS.Add(FCSharpMixinCompilerLibrary::MakeLiteralBPTerminal(
				Context, Node, UEdGraphSchema_K2::PC_Name,
				UCSharpMixinDelegate::GetInvokeFunctionName().ToString()));

			BindDelegateStatement.RHS.Add(DelegateBPTerminal);
		}
	}
}

#undef LOCTEXT_NAMESPACE
