#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraphPin.h"
#include "CSharpMixinPinInfo.generated.h"

USTRUCT()
struct FCSharpMixinPinInfo
{
	GENERATED_BODY()

	bool operator==(const FCSharpMixinPinInfo& InOther) const
	{
		return Name == InOther.Name && Type == InOther.Type &&
			Direction == InOther.Direction && ToolTip == InOther.ToolTip;
	}

	bool operator!=(const FCSharpMixinPinInfo& InOther) const
	{
		return !(*this == InOther);
	}

	UPROPERTY()
	FName Name;

	UPROPERTY()
	FEdGraphPinType Type;

	UPROPERTY()
	TEnumAsByte<EEdGraphPinDirection> Direction{EGPD_Input};

	UPROPERTY()
	FString ToolTip;
};
