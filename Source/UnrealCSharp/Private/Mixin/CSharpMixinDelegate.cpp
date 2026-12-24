#include "Mixin/CSharpMixinDelegate.h"
#include "Reflection/Function/FCSharpMixinDescriptor.h"
#include "Mixin/FCSharpMixinDescriptorRegistry.h"
#include "Mixin/FCSharpMixinDelegateRegistry.h"
#include "Mixin/FCSharpMixinMemberLibrary.h"

void UCSharpMixinDelegate::Invoke()
{
}

void UCSharpMixinDelegate::ProcessEvent(UFunction* Function, void* Parms)
{
	if (Function != nullptr && Function->GetFName() == GetInvokeFunctionName())
	{
		if (const auto FoundTarget = Target.Get();
			FoundTarget != nullptr && FCSharpMixinMemberLibrary::IsRuntimeAvailable())
		{
			if (const auto Descriptor = FCSharpMixinDescriptorRegistry::Get().GetDescriptor(
					FoundTarget->GetClass(), Type, Name, ParamCount);
				Descriptor != nullptr && Descriptor->GetFunctionHash() == FunctionHash &&
				LayoutHash != 0 && Descriptor->GetFunctionLayoutHash() == LayoutHash)
			{
				Descriptor->CallCSharp(FoundTarget, Parms);

				return;
			}
		}
	}

	Super::ProcessEvent(Function, Parms);
}

FName UCSharpMixinDelegate::GetInvokeFunctionName()
{
	static const FName InvokeFunctionName(GET_FUNCTION_NAME_CHECKED(UCSharpMixinDelegate, Invoke));

	return InvokeFunctionName;
}

UCSharpMixinDelegate* UCSharpMixinDelegate::GetOrCreate(UObject* InTarget,
                                                        const ECSharpMixinMemberType InType,
                                                        const FName& InName,
                                                        const int32 InParamCount,
                                                        const uint32 InFunctionHash,
                                                        const uint32 InLayoutHash)
{
	return InTarget != nullptr
		       ? FCSharpMixinDelegateRegistry::Get().GetOrCreate(InTarget, InType, InName, InParamCount, InFunctionHash,
		                                                         InLayoutHash)
		       : nullptr;
}
