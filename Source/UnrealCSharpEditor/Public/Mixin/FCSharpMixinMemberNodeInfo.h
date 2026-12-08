#pragma once

#include "CoreMinimal.h"
#include "Mixin/ECSharpMixinMemberType.h"

struct FCSharpMixinMemberNodeInfo
{
	TWeakObjectPtr<UClass> OwnerClass;

	ECSharpMixinMemberType Type{ECSharpMixinMemberType::Function};

	FName MemberName;

	int32 ParamCount{};

	bool bIsPure{};

	FString DisplayName;

	FString Category;

	FString ToolTip;
};
