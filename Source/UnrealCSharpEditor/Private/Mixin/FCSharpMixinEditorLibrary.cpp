#include "Mixin/FCSharpMixinEditorLibrary.h"
#include "Dynamic/FDynamicGeneratorCore.h"
#include "Mixin/FCSharpMixinMemberLibrary.h"
#include "Reflection/FReflection.h"
#include "Reflection/FClassReflection.h"
#include "Reflection/FReflectionRegistry.h"

void FCSharpMixinEditorLibrary::ForEachOverrideClassReflection(const TFunctionRef<void(FClassReflection*)>& InFunction)
{
	if (FCSharpMixinMemberLibrary::IsScriptDomainInitialized())
	{
		FDynamicGeneratorCore::Generator(FReflectionRegistry::Get().GetOverrideAttributeClass(),
		                                 [&InFunction](FClassReflection* InClassReflection)
		                                 {
			                                 if (InClassReflection != nullptr && InClassReflection->IsClass())
			                                 {
				                                 InFunction(InClassReflection);
			                                 }
		                                 });
	}
}

UClass* FCSharpMixinEditorLibrary::FindOwnerClass(const FClassReflection* InClassReflection)
{
	UClass* OwnerClass{};

	if (InClassReflection != nullptr)
	{
		if (const auto& PathName = InClassReflection->GetPathName(); !PathName.IsEmpty())
		{
			if (const auto Class = FindObject<UClass>(nullptr, *PathName);
				Class != nullptr && !Class->HasAnyClassFlags(CLASS_NewerVersionExists))
			{
				OwnerClass = Class;
			}
		}
	}

	return OwnerClass;
}

FString FCSharpMixinEditorLibrary::GetMemberDisplayName(const FCSharpMixinMember& InMember)
{
	const auto DisplayName = GetAttributeValue(
		InMember, FReflectionRegistry::Get().GetDisplayNameAttributeClass());

	return !DisplayName.IsEmpty() ? DisplayName : InMember.GetMemberName();
}

FString FCSharpMixinEditorLibrary::GetMemberCategory(const FCSharpMixinMember& InMember)
{
	return GetAttributeValue(InMember, FReflectionRegistry::Get().GetCategoryAttributeClass());
}

FString FCSharpMixinEditorLibrary::GetMemberTooltip(const FCSharpMixinMember& InMember)
{
	return GetAttributeValue(InMember, FReflectionRegistry::Get().GetToolTipAttributeClass());
}

FString FCSharpMixinEditorLibrary::GetAttributeValue(const FCSharpMixinMember& InMember,
                                                     const FClassReflection* InAttributeClass)
{
	if (const auto MemberReflection = InMember.GetReflection();
		MemberReflection != nullptr && InAttributeClass != nullptr && MemberReflection->HasAttribute(InAttributeClass))
	{
		return MemberReflection->GetAttributeValue(InAttributeClass);
	}

	return {};
}
