#pragma once

#include "CoreMinimal.h"
#include "Mixin/K2Node_CSharpMember.h"
#include "K2Node_CreateCSharpDelegate.generated.h"

UCLASS()
class UK2Node_CreateCSharpDelegate : public UK2Node_CSharpMember
{
	GENERATED_BODY()

public:
	virtual void AllocateDefaultPins() override;

	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;

	virtual FLinearColor GetNodeTitleColor() const override;

	virtual FSlateIcon GetIconAndTint(FLinearColor& OutColor) const override;

	virtual bool IsNodePure() const override { return true; }

	virtual bool IsActionFilteredOut(FBlueprintActionFilter const& Filter) override;

	virtual FNodeHandlingFunctor* CreateNodeHandler(FKismetCompilerContext& CompilerContext) const override;

	virtual bool IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin,
	                                    FString& OutReason) const override;

	virtual ECSharpMixinMemberType GetMemberType() const override;

	virtual bool IsMemberTypeSupported(ECSharpMixinMemberType InMemberType) const override;

	virtual FText GetMenuName(const FCSharpMixinMemberNodeInfo& InNodeInfo) const override;

protected:
	virtual void ValidateSignature(FCompilerResultsLog& MessageLog) const override;

public:
	UEdGraphPin* GetDelegateOutPin() const;

	UFunction* GetDelegateSignature() const;

	bool IsCompatibleWithSignature(const UFunction* InSignature, FString* OutReason = nullptr) const;

private:
	static const FName OutputDelegateName;

	static UFunction* GetSignatureFromPin(const UEdGraphPin* InPin);
};
