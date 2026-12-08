#include "Mixin/FCSharpMixinFunction.h"
#include "Mixin/FCSharpMixinMemberLibrary.h"
#include "Reflection/FMethodReflection.h"

FCSharpMixinFunction::FCSharpMixinFunction(FClassReflection* InClassReflection, UClass* InOwnerClass,
                                           FMethodReflection* InMethod) :
	Super(InClassReflection, InOwnerClass),
	Method(InMethod)
{
}

ECSharpMixinMemberType FCSharpMixinFunction::GetType() const
{
	return ECSharpMixinMemberType::Function;
}

const FReflection* FCSharpMixinFunction::GetReflection() const
{
	return Method;
}

int32 FCSharpMixinFunction::GetParamCount() const
{
	return Method != nullptr ? Method->GetParamCount() : 0;
}

bool FCSharpMixinFunction::IsPure() const
{
	return FCSharpMixinMemberLibrary::IsBlueprintPure(Method);
}

UFunction* FCSharpMixinFunction::MakeFunction(const FName& InBaseName) const
{
	return FCSharpMixinMemberLibrary::MakeFunction(*this, InBaseName);
}

TUniquePtr<FMethodReflection> FCSharpMixinFunction::MakeAccessorMethod() const
{
	return nullptr;
}
