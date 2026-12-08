#pragma once

#include "CoreMinimal.h"
#include "Mixin/FCSharpMixinMember.h"

class FClassReflection;

class FCSharpMixinEditorLibrary
{
public:
	static void ForEachOverrideClassReflection(const TFunctionRef<void(FClassReflection*)>& InFunction);

	static UClass* FindOwnerClass(const FClassReflection* InClassReflection);

public:
	static FString GetMemberDisplayName(const FCSharpMixinMember& InMember);

	static FString GetMemberCategory(const FCSharpMixinMember& InMember);

	static FString GetMemberTooltip(const FCSharpMixinMember& InMember);

private:
	static FString GetAttributeValue(const FCSharpMixinMember& InMember, const FClassReflection* InAttributeClass);
};
