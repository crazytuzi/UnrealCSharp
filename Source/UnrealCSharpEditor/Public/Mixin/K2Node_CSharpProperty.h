#pragma once

#include "CoreMinimal.h"
#include "Mixin/K2Node_CSharpMember.h"
#include "K2Node_CSharpProperty.generated.h"

UCLASS()
class UK2Node_CSharpProperty : public UK2Node_CSharpMember
{
	GENERATED_BODY()

public:
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;

	virtual FLinearColor GetNodeTitleColor() const override;

	virtual FSlateIcon GetIconAndTint(FLinearColor& OutColor) const override;

	virtual ECSharpMixinMemberType GetMemberType() const override;

	virtual bool IsMemberTypeSupported(ECSharpMixinMemberType InMemberType) const override;

	virtual void SetNodeInfo(const FCSharpMixinMemberNodeInfo& InNodeInfo) override;

	virtual FText GetMenuName(const FCSharpMixinMemberNodeInfo& InNodeInfo) const override;

public:
	UEdGraphPin* GetValuePin() const;

public:
	UPROPERTY()
	bool bIsSetter{};
};
