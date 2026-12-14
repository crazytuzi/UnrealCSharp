#include "Mixin/K2Node_CreateCSharpDelegate.h"
#include "KismetCompilerMisc.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/CompilerResultsLog.h"
#include "BlueprintActionFilter.h"
#include "EdGraphSchema_K2.h"
#include "Engine/MemberReference.h"
#include "GraphEditorSettings.h"
#include "Macro/MixinMacro.h"
#include "Mixin/FKCHandler_CreateCSharpDelegate.h"
#include "Mixin/CSharpMixinFunctionLibrary.h"
#include "Mixin/FCSharpMixinMemberLibrary.h"
#include "Mixin/FCSharpMixinEditorLibrary.h"
#include "UEVersion.h"
#if UE_F_APP_STYLE_GET
#include "Styling/AppStyle.h"
#else
#include "EditorStyleSet.h"
#endif

#define LOCTEXT_NAMESPACE "K2Node_CreateCSharpDelegate"

const FName UK2Node_CreateCSharpDelegate::OutputDelegateName(TEXT("OutputDelegate"));

void UK2Node_CreateCSharpDelegate::AllocateDefaultPins()
{
	RefreshNodeInfo();

	CreateTargetPin();

	if (const auto DelegatePin = CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Delegate, OutputDelegateName))
	{
		DelegatePin->PinFriendlyName = LOCTEXT("DelegateOutPin", "Event");
	}
}

FText UK2Node_CreateCSharpDelegate::GetNodeTitle(const ENodeTitleType::Type TitleType) const
{
	const auto Name = FText::FromString(!DisplayName.IsEmpty() ? DisplayName : MemberName.ToString());

	auto TitleText = FText::Format(LOCTEXT("Title", "Create Event: {0}"), Name);

	if (TitleType == ENodeTitleType::FullTitle)
	{
		TitleText = FText::Format(LOCTEXT("FullTitle", "Create Event (C#)\n{0}"), Name);
	}

	return TitleText;
}

FLinearColor UK2Node_CreateCSharpDelegate::GetNodeTitleColor() const
{
	return GetDefault<UGraphEditorSettings>()->PureFunctionCallNodeTitleColor;
}

FSlateIcon UK2Node_CreateCSharpDelegate::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = GetNodeTitleColor();

	return FSlateIcon(
#if UE_F_APP_STYLE_GET
		FAppStyle::GetAppStyleSetName(),
#else
		FEditorStyle::GetStyleSetName(),
#endif
		"GraphEditor.Delegate_16x");
}

bool UK2Node_CreateCSharpDelegate::IsActionFilteredOut(FBlueprintActionFilter const& Filter)
{
	auto bFilteredOut = Super::IsActionFilteredOut(Filter);

	if (!bFilteredOut)
	{
		for (const auto Pin : Filter.Context.Pins)
		{
			if (const auto Function = GetSignatureFromPin(Pin))
			{
				if (!IsCompatibleWithSignature(Function))
				{
					bFilteredOut = true;

					break;
				}
			}
		}
	}

	return bFilteredOut;
}


FNodeHandlingFunctor* UK2Node_CreateCSharpDelegate::CreateNodeHandler(FKismetCompilerContext& CompilerContext) const
{
	return new FKCHandler_CreateCSharpDelegate(CompilerContext);
}

bool UK2Node_CreateCSharpDelegate::IsConnectionDisallowed(const UEdGraphPin* MyPin,
                                                          const UEdGraphPin* OtherPin,
                                                          FString& OutReason) const
{
	auto bDisallowed = Super::IsConnectionDisallowed(MyPin, OtherPin, OutReason);

	if (!bDisallowed && MyPin != nullptr && OtherPin != nullptr && MyPin->PinName == OutputDelegateName)
	{
		if (const auto Function = GetSignatureFromPin(OtherPin))
		{
			bDisallowed = !IsCompatibleWithSignature(Function, &OutReason);
		}
	}

	return bDisallowed;
}

ECSharpMixinMemberType UK2Node_CreateCSharpDelegate::GetMemberType() const
{
	return ECSharpMixinMemberType::Function;
}

bool UK2Node_CreateCSharpDelegate::IsMemberTypeSupported(const ECSharpMixinMemberType InMemberType) const
{
	return InMemberType == ECSharpMixinMemberType::Function;
}

FText UK2Node_CreateCSharpDelegate::GetMenuName(const FCSharpMixinMemberNodeInfo& InNodeInfo) const
{
	return FText::Format(LOCTEXT("CreateEventMenuName", "Create Event: {0}"),
	                     FText::FromString(InNodeInfo.DisplayName));
}

void UK2Node_CreateCSharpDelegate::ValidateSignature(FCompilerResultsLog& MessageLog) const
{
	if (OwnerClass != nullptr)
	{
		if (!FCSharpMixinMemberLibrary::IsScriptDomainInitialized())
		{
			const auto Message = LOCTEXT("DomainNotReady",
			                             "C# runtime is not ready, @@ is compiled with its cached signature");

			if (IsRunningCommandlet())
			{
				MessageLog.Error(*Message.ToString(), this);
			}
			else
			{
				MessageLog.Warning(*Message.ToString(), this);
			}
		}
		else
		{
			if (const auto Member = FindMember())
			{
				if (const auto Function = Member->MakeFunction(*MIXIN_K2_NODE_FUNCTION_OBJECT_NAME))
				{
					ON_SCOPE_EXIT
					{
						FCSharpMixinMemberLibrary::DestroyFunction(Function);
					};

					if (FCSharpMixinMemberLibrary::GetFunctionHash(Function) != FunctionHash ||
						Member->GetParamCount() != ParamCount)
					{
						const auto Message = LOCTEXT(
							"FunctionChanged",
							"@@ does not match the C# signature, right-click Refresh Nodes and recompile");

						if (IsRunningCommandlet())
						{
							MessageLog.Error(*Message.ToString(), this);
						}
						else
						{
							MessageLog.Warning(*Message.ToString(), this);
						}
					}
				}
				else
				{
					MessageLog.Error(*LOCTEXT("UnsupportedFunction",
					                          "The C# signature of @@ contains a type not supported by Blueprint").
					                 ToString(), this);
				}
			}
			else
			{
				MessageLog.Error(*FText::Format(
					                 LOCTEXT("MemberMissing",
					                         "Blueprint-callable method {1} was not found in C# class {0} (@@)"),
					                 GetOwnerClassDisplayName(), FText::FromName(MemberName)).ToString(), this);
			}
		}
	}
	else
	{
		MessageLog.Error(*FText::Format(
			                 LOCTEXT("OwnerClassMissing",
			                         "The owner class of C# member {0} referenced by @@ is missing"),
			                 FText::FromName(MemberName)).ToString(), this);
	}
}

UEdGraphPin* UK2Node_CreateCSharpDelegate::GetDelegateOutPin() const
{
	return FindPin(OutputDelegateName, EGPD_Output);
}

UFunction* UK2Node_CreateCSharpDelegate::GetDelegateSignature() const
{
	if (const auto DelegatePin = GetDelegateOutPin();
		DelegatePin != nullptr && !DelegatePin->LinkedTo.IsEmpty() && DelegatePin->LinkedTo[0] != nullptr)
	{
		return GetSignatureFromPin(FBlueprintEditorUtils::FindFirstCompilerRelevantLinkedPin(DelegatePin->LinkedTo[0]));
	}

	return nullptr;
}

bool UK2Node_CreateCSharpDelegate::IsCompatibleWithSignature(const UFunction* InSignature, FString* OutReason) const
{
	if (InSignature == nullptr)
	{
		if (OutReason != nullptr)
		{
			*OutReason = LOCTEXT("NoSignature", "No delegate signature is connected to @@").ToString();
		}

		return false;
	}

	const auto Member = FindMember();

	if (!Member.IsValid())
	{
		if (OutReason != nullptr)
		{
			*OutReason = FText::Format(
				LOCTEXT("MemberUnresolvable",
				        "C# method {0} could not be resolved, is the C# runtime ready? @@"),
				FText::FromName(MemberName)).ToString();
		}

		return false;
	}

	const auto Function = Member->MakeFunction(*MIXIN_K2_NODE_FUNCTION_OBJECT_NAME);

	if (Function == nullptr)
	{
		if (OutReason != nullptr)
		{
			*OutReason = LOCTEXT("UnsupportedFunction",
			                     "The C# signature of @@ contains a type not supported by Blueprint").ToString();
		}

		return false;
	}

	ON_SCOPE_EXIT
	{
		FCSharpMixinMemberLibrary::DestroyFunction(Function);
	};

	const auto bCompatible = Function->IsSignatureCompatibleWith(InSignature) &&
		FCSharpMixinMemberLibrary::GetFunctionLayoutHash(Function) ==
		FCSharpMixinMemberLibrary::GetFunctionLayoutHash(InSignature);

	if (!bCompatible && OutReason != nullptr)
	{
		*OutReason = FText::Format(
			LOCTEXT("IncompatibleFunction",
			        "C# method {0} does not match the delegate signature (Blueprint Float maps to C# double)"),
			FText::FromName(MemberName)).ToString();
	}

	return bCompatible;
}

UFunction* UK2Node_CreateCSharpDelegate::GetSignatureFromPin(const UEdGraphPin* InPin)
{
	if (InPin != nullptr && InPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Delegate)
	{
		return FMemberReference::ResolveSimpleMemberReference<UFunction>(InPin->PinType.PinSubCategoryMemberReference);
	}

	return nullptr;
}

#undef LOCTEXT_NAMESPACE
