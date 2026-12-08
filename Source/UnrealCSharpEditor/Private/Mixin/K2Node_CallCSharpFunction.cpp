#include "Mixin/K2Node_CallCSharpFunction.h"
#include "UEVersion.h"
#if UE_F_APP_STYLE_GET
#include "Styling/AppStyle.h"
#else
#include "EditorStyleSet.h"
#endif

#define LOCTEXT_NAMESPACE "K2Node_CallCSharpFunction"

FText UK2Node_CallCSharpFunction::GetNodeTitle(const ENodeTitleType::Type TitleType) const
{
	const auto Title = FText::FromString(!DisplayName.IsEmpty() ? DisplayName : MemberName.ToString());

	auto TitleText = Title;

	if (TitleType == ENodeTitleType::FullTitle)
	{
		TitleText = IsTargetSelf()
			            ? FText::Format(LOCTEXT("FullTitleSelf", "{0}\nC#"), Title)
			            : FText::Format(LOCTEXT("FullTitle", "{0}\nTarget is {1} (C#)"), Title,
			                            GetOwnerClassDisplayName());
	}

	return TitleText;
}

FSlateIcon UK2Node_CallCSharpFunction::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = GetNodeTitleColor();

	return FSlateIcon(
#if UE_F_APP_STYLE_GET
		FAppStyle::GetAppStyleSetName(),
#else
		FEditorStyle::GetStyleSetName(),
#endif
		"Kismet.AllClasses.FunctionIcon");
}

ECSharpMixinMemberType UK2Node_CallCSharpFunction::GetMemberType() const
{
	return ECSharpMixinMemberType::Function;
}

bool UK2Node_CallCSharpFunction::IsMemberTypeSupported(const ECSharpMixinMemberType InMemberType) const
{
	return InMemberType == ECSharpMixinMemberType::Function;
}

#undef LOCTEXT_NAMESPACE
