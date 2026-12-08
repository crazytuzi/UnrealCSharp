#include "Mixin/CSharpMixinFunctionLibrary.h"
#include "UObject/ScriptMacros.h"
#include "Reflection/Function/FCSharpMixinDescriptor.h"
#include "Mixin/CSharpMixinDelegate.h"
#include "Mixin/FCSharpMixinDescriptorRegistry.h"
#include "Mixin/FCSharpMixinMemberLibrary.h"

void UCSharpMixinFunctionLibrary::CallCSharpFunction(UObject*, FName, int32, int32, bool)
{
}

void UCSharpMixinFunctionLibrary::GetCSharpProperty(UObject*, FName, int32, int32, bool)
{
}

void UCSharpMixinFunctionLibrary::SetCSharpProperty(UObject*, FName, int32, int32, bool)
{
}

DEFINE_FUNCTION(UCSharpMixinFunctionLibrary::execCallCSharpFunction)
{
	CallCSharp(Stack, ECSharpMixinMemberType::Function);
}

DEFINE_FUNCTION(UCSharpMixinFunctionLibrary::execGetCSharpProperty)
{
	CallCSharp(Stack, ECSharpMixinMemberType::PropertyGet);
}

DEFINE_FUNCTION(UCSharpMixinFunctionLibrary::execSetCSharpProperty)
{
	CallCSharp(Stack, ECSharpMixinMemberType::PropertySet);
}

UObject* UCSharpMixinFunctionLibrary::GetCSharpDelegate(UObject* InTarget, const FName InName,
                                                        const int32 InParamCount, const int32 InFunctionHash,
                                                        const int32 InLayoutHash)
{
	return UCSharpMixinDelegate::GetOrCreate(InTarget, ECSharpMixinMemberType::Function, InName, InParamCount,
	                                         static_cast<uint32>(InFunctionHash), static_cast<uint32>(InLayoutHash));
}

UFunction* UCSharpMixinFunctionLibrary::GetGetCallCSharpFunctionFunction()
{
	return StaticClass()->FindFunctionByName(
		GET_FUNCTION_NAME_CHECKED(UCSharpMixinFunctionLibrary, CallCSharpFunction));
}

UFunction* UCSharpMixinFunctionLibrary::GetGetCSharpPropertyFunction()
{
	return StaticClass()->FindFunctionByName(
		GET_FUNCTION_NAME_CHECKED(UCSharpMixinFunctionLibrary, GetCSharpProperty));
}

UFunction* UCSharpMixinFunctionLibrary::GetSetCSharpPropertyFunction()
{
	return StaticClass()->FindFunctionByName(
		GET_FUNCTION_NAME_CHECKED(UCSharpMixinFunctionLibrary, SetCSharpProperty));
}

UFunction* UCSharpMixinFunctionLibrary::GetGetCSharpDelegateFunction()
{
	return StaticClass()->FindFunctionByName(
		GET_FUNCTION_NAME_CHECKED(UCSharpMixinFunctionLibrary, GetCSharpDelegate));
}

void UCSharpMixinFunctionLibrary::CallCSharp(FFrame& Stack, const ECSharpMixinMemberType InType)
{
	P_GET_OBJECT(UObject, InTarget);

	P_GET_PROPERTY(FNameProperty, InName);

	P_GET_PROPERTY(FIntProperty, InParamCount);

	P_GET_PROPERTY(FIntProperty, InFunctionHash);

	P_GET_UBOOL(bHasReturnValue);

	P_NATIVE_BEGIN;

		FCSharpMixinDescriptor* Descriptor{};

		if (InTarget != nullptr && FCSharpMixinMemberLibrary::IsRuntimeAvailable())
		{
			Descriptor = FCSharpMixinDescriptorRegistry::Get().GetDescriptor(InTarget->GetClass(), InType, InName,
			                                                                 InParamCount);

			if (Descriptor != nullptr && Descriptor->GetFunctionHash() != static_cast<uint32>(InFunctionHash))
			{
				Descriptor = nullptr;
			}
		}

		if (Descriptor != nullptr)
		{
			Descriptor->CallCSharp(InTarget, Stack);
		}
		else
		{
			const auto ParamCount = InType == ECSharpMixinMemberType::PropertySet ? 1 : InParamCount;

			FCSharpMixinDescriptor::SkipArguments(Stack, ParamCount, bHasReturnValue);
		}

	P_NATIVE_END;

	P_FINISH;
}
