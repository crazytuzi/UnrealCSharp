#pragma once

#include "CoreMinimal.h"
#include "ECSharpMixinMemberType.generated.h"

UENUM()
enum class ECSharpMixinMemberType : uint8
{
	Function,
	PropertyGet,
	PropertySet
};
