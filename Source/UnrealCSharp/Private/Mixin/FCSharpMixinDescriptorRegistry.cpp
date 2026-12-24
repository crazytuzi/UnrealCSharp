#include "Mixin/FCSharpMixinDescriptorRegistry.h"
#include "UObject/UObjectGlobals.h"
#include "Delegate/FUnrealCSharpModuleDelegates.h"
#include "Macro/MixinMacro.h"
#include "Reflection/FMethodReflection.h"
#include "Reflection/Function/FCSharpMixinDescriptor.h"
#include "Mixin/FCSharpMixinMemberLibrary.h"

FCSharpMixinDescriptorRegistry::FCSharpMixinDescriptorRegistry()
{
	OnUnrealCSharpModuleActiveDelegateHandle = FUnrealCSharpModuleDelegates::GetOnUnrealCSharpModuleActive().
		AddRaw(this, &FCSharpMixinDescriptorRegistry::OnUnrealCSharpModuleActive);

	OnUnrealCSharpModuleInActiveDelegateHandle = FUnrealCSharpModuleDelegates::GetOnUnrealCSharpModuleInActive().
		AddRaw(this, &FCSharpMixinDescriptorRegistry::OnUnrealCSharpModuleInActive);

	OnModuleShutdownDelegateHandle = FUnrealCSharpModuleDelegates::GetOnModuleShutdown().
		AddRaw(this, &FCSharpMixinDescriptorRegistry::Deinitialize);
}

FCSharpMixinDescriptorRegistry& FCSharpMixinDescriptorRegistry::Get()
{
	static FCSharpMixinDescriptorRegistry Registry;

	return Registry;
}

FCSharpMixinDescriptor* FCSharpMixinDescriptorRegistry::GetDescriptor(
	UClass* InClass, const ECSharpMixinMemberType InType, const FName& InName, const int32 InParamCount)
{
	FCSharpMixinDescriptor* Descriptor{};

	if (InClass != nullptr)
	{
		if (!OnPostGarbageCollectDelegateHandle.IsValid())
		{
			OnPostGarbageCollectDelegateHandle = FCoreUObjectDelegates::GetPostGarbageCollect().AddRaw(
				this, &FCSharpMixinDescriptorRegistry::OnPostGarbageCollect);
		}

		TUniquePtr<FCSharpMixinFunction> FoundFunction;

		TUniquePtr<FCSharpMixinProperty> FoundProperty;

		UClass* OwnerClass{};

		if (InType == ECSharpMixinMemberType::Function)
		{
			FoundFunction = FCSharpMixinMemberLibrary::FindFunction(InClass, InName, InParamCount);

			OwnerClass = FoundFunction.IsValid() ? FoundFunction->GetOwnerClass() : nullptr;
		}
		else
		{
			FoundProperty = FCSharpMixinMemberLibrary::FindProperty(InClass, InType, InName);

			OwnerClass = FoundProperty.IsValid() ? FoundProperty->GetOwnerClass() : nullptr;
		}

		if (OwnerClass != nullptr)
		{
			const auto Key = FKey{OwnerClass, InType, InName, InParamCount};

			if (const auto FoundDescriptor = MixinDescriptors.Find(Key))
			{
				Descriptor = FoundDescriptor->Get();
			}
			else
			{
				const auto FunctionName = FName(*FString::Printf(
					TEXT("%s_%s_%s"), *MIXIN_FUNCTION_OBJECT_NAME, *OwnerClass->GetName(),
					*InName.ToString()));

				TUniquePtr<FCSharpMixinDescriptor> UniqueDescriptor;

				if (InType == ECSharpMixinMemberType::Function)
				{
					if (const auto Function = FoundFunction->MakeFunction(FunctionName))
					{
						UniqueDescriptor = MakeUnique<FCSharpMixinDescriptor>(
							FoundFunction->Method, Function, nullptr, true);
					}
				}
				else
				{
					if (auto AccessorMethod = FoundProperty->MakeAccessorMethod(); AccessorMethod.IsValid())
					{
						if (const auto Function = FoundProperty->MakeFunction(FunctionName))
						{
							UniqueDescriptor = MakeUnique<FCSharpMixinDescriptor>(nullptr, Function,
								MoveTemp(AccessorMethod), true);
						}
					}
				}

				if (UniqueDescriptor.IsValid())
				{
					Descriptor = MixinDescriptors.Add(Key, MoveTemp(UniqueDescriptor)).Get();
				}
			}
		}
	}

	return Descriptor;
}

void FCSharpMixinDescriptorRegistry::Reset()
{
	MixinDescriptors.Empty();

	if (OnPostGarbageCollectDelegateHandle.IsValid())
	{
		FCoreUObjectDelegates::GetPostGarbageCollect().Remove(OnPostGarbageCollectDelegateHandle);

		OnPostGarbageCollectDelegateHandle.Reset();
	}
}

void FCSharpMixinDescriptorRegistry::Deinitialize()
{
	if (OnModuleShutdownDelegateHandle.IsValid())
	{
		FUnrealCSharpModuleDelegates::GetOnModuleShutdown().Remove(OnModuleShutdownDelegateHandle);

		OnModuleShutdownDelegateHandle.Reset();
	}

	if (OnUnrealCSharpModuleInActiveDelegateHandle.IsValid())
	{
		FUnrealCSharpModuleDelegates::GetOnUnrealCSharpModuleInActive().Remove(
			OnUnrealCSharpModuleInActiveDelegateHandle);

		OnUnrealCSharpModuleInActiveDelegateHandle.Reset();
	}

	if (OnUnrealCSharpModuleActiveDelegateHandle.IsValid())
	{
		FUnrealCSharpModuleDelegates::GetOnUnrealCSharpModuleActive().Remove(OnUnrealCSharpModuleActiveDelegateHandle);

		OnUnrealCSharpModuleActiveDelegateHandle.Reset();
	}

	Reset();
}

void FCSharpMixinDescriptorRegistry::OnUnrealCSharpModuleActive()
{
	Reset();
}

void FCSharpMixinDescriptorRegistry::OnUnrealCSharpModuleInActive()
{
	Reset();
}

void FCSharpMixinDescriptorRegistry::OnPostGarbageCollect()
{
	for (auto Iterator = MixinDescriptors.CreateIterator(); Iterator; ++Iterator)
	{
		if (!Iterator.Key().Class.IsValid())
		{
			Iterator.RemoveCurrent();
		}
	}
}
