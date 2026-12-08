#pragma once

#include "CoreMinimal.h"
#include "Mixin/K2Node_CSharpMember.h"
#include "K2Node_CallCSharpFunction.generated.h"

UCLASS()
class UK2Node_CallCSharpFunction : public UK2Node_CSharpMember
{
	GENERATED_BODY()

public:
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;

	virtual FSlateIcon GetIconAndTint(FLinearColor& OutColor) const override;

	virtual ECSharpMixinMemberType GetMemberType() const override;

	virtual bool IsMemberTypeSupported(ECSharpMixinMemberType InMemberType) const override;
};
