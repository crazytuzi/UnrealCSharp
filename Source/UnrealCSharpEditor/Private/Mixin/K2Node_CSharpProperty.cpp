#include "Mixin/K2Node_CSharpProperty.h"
#include "EdGraphSchema_K2.h"
#include "UEVersion.h"
#if UE_F_APP_STYLE_GET
#include "Styling/AppStyle.h"
#else
#include "EditorStyleSet.h"
#endif

#define LOCTEXT_NAMESPACE "K2Node_CSharpProperty"

FText UK2Node_CSharpProperty::GetNodeTitle(const ENodeTitleType::Type TitleType) const
{
	const auto Name = FText::FromString(!DisplayName.IsEmpty() ? DisplayName : MemberName.ToString());

	const auto Title = bIsSetter
		                   ? FText::Format(LOCTEXT("SetTitle", "Set {0} (C#)"), Name)
		                   : FText::Format(LOCTEXT("GetTitle", "Get {0} (C#)"), Name);

	return TitleType == ENodeTitleType::FullTitle && !IsTargetSelf()
		       ? FText::Format(LOCTEXT("FullTitle", "{0}\nTarget is {1}"), Title, GetOwnerClassDisplayName())
		       : Title;
}

FLinearColor UK2Node_CSharpProperty::GetNodeTitleColor() const
{
	if (const auto ValuePin = GetValuePin())
	{
		return GetDefault<UEdGraphSchema_K2>()->GetPinTypeColor(ValuePin->PinType);
	}

	return Super::GetNodeTitleColor();
}

FSlateIcon UK2Node_CSharpProperty::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = GetNodeTitleColor();

	return FSlateIcon(
#if UE_F_APP_STYLE_GET
		FAppStyle::GetAppStyleSetName(),
#else
		FEditorStyle::GetStyleSetName(),
#endif
		"Kismet.AllClasses.VariableIcon");
}

ECSharpMixinMemberType UK2Node_CSharpProperty::GetMemberType() const
{
	return bIsSetter ? ECSharpMixinMemberType::PropertySet : ECSharpMixinMemberType::PropertyGet;
}

bool UK2Node_CSharpProperty::IsMemberTypeSupported(const ECSharpMixinMemberType InMemberType) const
{
	return InMemberType != ECSharpMixinMemberType::Function;
}

void UK2Node_CSharpProperty::SetNodeInfo(const FCSharpMixinMemberNodeInfo& InNodeInfo)
{
	Super::SetNodeInfo(InNodeInfo);

	bIsSetter = InNodeInfo.Type == ECSharpMixinMemberType::PropertySet;

	bIsPure = !bIsSetter;
}

FText UK2Node_CSharpProperty::GetMenuName(const FCSharpMixinMemberNodeInfo& InNodeInfo) const
{
	const auto Name = FText::FromString(InNodeInfo.DisplayName);

	return InNodeInfo.Type == ECSharpMixinMemberType::PropertySet
		       ? FText::Format(LOCTEXT("GetMenuName", "Set {0}"), Name)
		       : FText::Format(LOCTEXT("SetMenuName", "Get {0}"), Name);
}

UEdGraphPin* UK2Node_CSharpProperty::GetValuePin() const
{
	TArray<UEdGraphPin*> ParameterPins;

	GetParameterPins(ParameterPins);

	return !ParameterPins.IsEmpty() ? ParameterPins[0] : nullptr;
}

#undef LOCTEXT_NAMESPACE
