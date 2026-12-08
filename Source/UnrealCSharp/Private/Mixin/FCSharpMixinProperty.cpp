#include "Mixin/FCSharpMixinProperty.h"
#include "Mixin/FCSharpMixinMemberLibrary.h"
#include "Reflection/FMethodReflection.h"
#include "Reflection/FPropertyReflection.h"

FCSharpMixinProperty::FCSharpMixinProperty(FClassReflection* InClassReflection, UClass* InOwnerClass,
                                           FPropertyReflection* InProperty, const bool bInIsSetter) :
	Super(InClassReflection, InOwnerClass),
	Property(InProperty),
	bIsSetter(bInIsSetter)
{
}

ECSharpMixinMemberType FCSharpMixinProperty::GetType() const
{
	return bIsSetter ? ECSharpMixinMemberType::PropertySet : ECSharpMixinMemberType::PropertyGet;
}

const FReflection* FCSharpMixinProperty::GetReflection() const
{
	return Property;
}

bool FCSharpMixinProperty::IsPure() const
{
	return !bIsSetter;
}

UFunction* FCSharpMixinProperty::MakeFunction(const FName& InBaseName) const
{
	return FCSharpMixinMemberLibrary::MakeFunction(*this, InBaseName);
}

TUniquePtr<FMethodReflection> FCSharpMixinProperty::MakeAccessorMethod() const
{
	return FCSharpMixinMemberLibrary::MakeAccessorMethod(*this);
}
