#include "Mixin/FCSharpMixinMember.h"
#include "Reflection/FReflection.h"

FCSharpMixinMember::FCSharpMixinMember(FClassReflection* InClassReflection, UClass* InOwnerClass) :
	ClassReflection(InClassReflection),
	OwnerClass(InOwnerClass)
{
}

bool FCSharpMixinMember::IsValid() const
{
	return ClassReflection != nullptr && OwnerClass != nullptr && GetReflection() != nullptr;
}

int32 FCSharpMixinMember::GetParamCount() const
{
	return 0;
}

FString FCSharpMixinMember::GetMemberName() const
{
	const auto Reflection = GetReflection();

	return Reflection != nullptr ? Reflection->GetName() : FString();
}

FClassReflection* FCSharpMixinMember::GetClassReflection() const
{
	return ClassReflection;
}

UClass* FCSharpMixinMember::GetOwnerClass() const
{
	return OwnerClass;
}
