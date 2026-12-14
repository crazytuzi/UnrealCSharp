#include "Mixin/FCSharpMixinFunctionRegistry.h"
#include "UObject/Class.h"
#include "UObject/UObjectArray.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/ScriptMacros.h"
#include "Common/FRuntimeFunctionRegistry.h"
#include "Delegate/FUnrealCSharpCoreModuleDelegates.h"
#include "Delegate/FUnrealCSharpModuleDelegates.h"
#include "Dynamic/FDynamicGeneratorCore.h"
#include "Macro/MixinMacro.h"
#include "Misc/CoreDelegates.h"
#include "Mixin/FCSharpMixinFunction.h"
#include "Mixin/FCSharpMixinMemberLibrary.h"
#include "Mixin/FCSharpMixinProperty.h"
#include "Registry/FCSharpBind.h"
#include "Reflection/FClassReflection.h"
#include "Reflection/FReflectionRegistry.h"

FCSharpMixinFunctionRegistry FCSharpMixinFunctionRegistry::Registry;

FCSharpMixinFunctionRegistry::FCSharpMixinFunctionRegistry()
{
	OnEndGeneratorDelegateHandle = FUnrealCSharpCoreModuleDelegates::OnEndGenerator.AddRaw(
		this, &FCSharpMixinFunctionRegistry::RegisterFunctions);

	OnEndDynamicGeneratorDelegateHandle = FUnrealCSharpCoreModuleDelegates::OnEndDynamicGenerator.AddRaw(
		this, &FCSharpMixinFunctionRegistry::RegisterFunctions);

	OnUnrealCSharpModuleActiveDelegateHandle = FUnrealCSharpModuleDelegates::GetOnUnrealCSharpModuleActive().
		AddRaw(this, &FCSharpMixinFunctionRegistry::RegisterFunctions);

	OnUnrealCSharpModuleInActiveDelegateHandle = FUnrealCSharpModuleDelegates::GetOnUnrealCSharpModuleInActive().
		AddRaw(this, &FCSharpMixinFunctionRegistry::OnUnrealCSharpModuleInActive);

	OnModuleShutdownDelegateHandle = FUnrealCSharpModuleDelegates::GetOnModuleShutdown().AddRaw(
		this, &FCSharpMixinFunctionRegistry::Deinitialize);
}

FCSharpMixinFunctionRegistry& FCSharpMixinFunctionRegistry::Get()
{
	return Registry;
}

void FCSharpMixinFunctionRegistry::RegisterFunctions()
{
	if (!OnPostGarbageCollectDelegateHandle.IsValid())
	{
		OnPostGarbageCollectDelegateHandle = FCoreUObjectDelegates::GetPostGarbageCollect().AddRaw(
			this, &FCSharpMixinFunctionRegistry::OnPostGarbageCollect);
	}

	if (!OnPreExitDelegateHandle.IsValid())
	{
		OnPreExitDelegateHandle = FCoreDelegates::OnPreExit.AddRaw(this, &FCSharpMixinFunctionRegistry::Reset);
	}

	if (FCSharpMixinMemberLibrary::IsScriptDomainInitialized())
	{
		if (const auto OverrideAttributeClass = FReflectionRegistry::Get().GetOverrideAttributeClass())
		{
			FDynamicGeneratorCore::Generator(OverrideAttributeClass, [this](FClassReflection* InClassReflection)
			{
				if (InClassReflection != nullptr)
				{
					if (const auto Class = FindObject<UClass>(nullptr, *InClassReflection->GetPathName()))
					{
						Register(Class);
					}
				}
			});
		}
	}
}

FCSharpMixinDescriptor* FCSharpMixinFunctionRegistry::AddDescriptor(UFunction* InFunction,
                                                                    TUniquePtr<FCSharpMixinDescriptor>&& InDescriptor)
{
	return InFunction != nullptr && InDescriptor.IsValid()
		       ? MixinDescriptors.Add(TWeakObjectPtr<UFunction>(InFunction), MoveTemp(InDescriptor)).Get()
		       : nullptr;
}

FCSharpMixinDescriptor* FCSharpMixinFunctionRegistry::FindDescriptor(UFunction* InFunction) const
{
	if (InFunction != nullptr)
	{
		if (const auto FoundDescriptor = MixinDescriptors.Find(TWeakObjectPtr<UFunction>(InFunction)))
		{
			return FoundDescriptor->Get();
		}
	}

	return nullptr;
}

void FCSharpMixinFunctionRegistry::Reset()
{
	DestroyFunctions();

	if (OnPreExitDelegateHandle.IsValid())
	{
		FCoreDelegates::OnPreExit.Remove(OnPreExitDelegateHandle);

		OnPreExitDelegateHandle.Reset();
	}

	if (OnPostGarbageCollectDelegateHandle.IsValid())
	{
		FCoreUObjectDelegates::GetPostGarbageCollect().Remove(OnPostGarbageCollectDelegateHandle);

		OnPostGarbageCollectDelegateHandle.Reset();
	}
}

void FCSharpMixinFunctionRegistry::Deinitialize()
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
		FUnrealCSharpModuleDelegates::GetOnUnrealCSharpModuleActive().Remove(
			OnUnrealCSharpModuleActiveDelegateHandle);

		OnUnrealCSharpModuleActiveDelegateHandle.Reset();
	}

	if (OnEndDynamicGeneratorDelegateHandle.IsValid())
	{
		FUnrealCSharpCoreModuleDelegates::OnEndDynamicGenerator.Remove(OnEndDynamicGeneratorDelegateHandle);

		OnEndDynamicGeneratorDelegateHandle.Reset();
	}

	if (OnEndGeneratorDelegateHandle.IsValid())
	{
		FUnrealCSharpCoreModuleDelegates::OnEndGenerator.Remove(OnEndGeneratorDelegateHandle);

		OnEndGeneratorDelegateHandle.Reset();
	}

	Reset();

#if WITH_EDITOR
	FRuntimeFunctionRegistry::Empty();
#endif
}

DEFINE_FUNCTION(FCSharpMixinFunctionRegistry::exec)
{
	const auto Function = Stack.CurrentNativeFunction;

	if (const auto FoundDescriptor = Get().FindDescriptor(Function))
	{
		FoundDescriptor->CallCSharp(Context, Stack, RESULT_PARAM);
	}
}

void FCSharpMixinFunctionRegistry::OnPostGarbageCollect()
{
	for (auto Iterator = MixinDescriptors.CreateIterator(); Iterator; ++Iterator)
	{
		if (!Iterator.Key().IsValid())
		{
			Iterator.RemoveCurrent();
		}
	}
}

void FCSharpMixinFunctionRegistry::OnUnrealCSharpModuleInActive()
{
	MixinDescriptors.Empty();
}

void FCSharpMixinFunctionRegistry::DestroyFunctions()
{
	for (const auto& Pair : MixinDescriptors)
	{
		if (const auto Function = Pair.Key.Get())
		{
			FCSharpBind::RemoveFunctionFromClass(Function);

			if (Function->IsRooted())
			{
				Function->RemoveFromRoot();
			}

			Function->MarkAsGarbage();
		}
	}

	MixinDescriptors.Empty();
}

void FCSharpMixinFunctionRegistry::Register(UClass* InClass)
{
	if (InClass != nullptr)
	{
		if (const auto OverrideClassReflection = FCSharpMixinMemberLibrary::GetOverrideClassReflection(InClass))
		{
			FCSharpMixinMemberLibrary::ForEachBlueprintMember(
				OverrideClassReflection, InClass, [this, InClass](const FCSharpMixinMember& InMember)
				{
					RegisterMember(InClass, InMember);
				});
		}
	}
}

void FCSharpMixinFunctionRegistry::RegisterMember(UClass* InClass, const FCSharpMixinMember& InMember)
{
	switch (InMember.GetType())
	{
	case ECSharpMixinMemberType::Function:
		{
			const auto Name = FName(*InMember.GetMemberName());

			RegisterMemberFunction(InClass, InMember, GetOrCreateFunction(InClass, InMember, Name));

			break;
		}

	case ECSharpMixinMemberType::PropertyGet:
		{
			const auto Name = FName(*(MIXIN_PROPERTY_GETTER_PREFIX + InMember.GetMemberName()));

			RegisterMemberFunction(InClass, InMember, GetOrCreateFunction(InClass, InMember, Name));

			break;
		}

	default:
		break;
	}
}

void FCSharpMixinFunctionRegistry::RegisterMemberFunction(UClass* InClass, const FCSharpMixinMember& InMember,
                                                          UFunction* InFunction)
{
	if (InFunction == nullptr || FindDescriptor(InFunction) != nullptr)
	{
		return;
	}

	if (!RegisterExecFunction(InClass, InFunction))
	{
		return;
	}

	TUniquePtr<FCSharpMixinDescriptor> Descriptor;

	if (InMember.GetType() == ECSharpMixinMemberType::Function)
	{
		const auto MixinFunction = static_cast<const FCSharpMixinFunction*>(&InMember);

		Descriptor = MakeUnique<FCSharpMixinDescriptor>(MixinFunction->Method, InFunction, nullptr, false);
	}
	else
	{
		const auto MixinProperty = static_cast<const FCSharpMixinProperty*>(&InMember);

		auto AccessorMethod = MixinProperty->MakeAccessorMethod();

		Descriptor = MakeUnique<FCSharpMixinDescriptor>(nullptr, InFunction, MoveTemp(AccessorMethod), false);
	}

	AddDescriptor(InFunction, MoveTemp(Descriptor));
}

bool FCSharpMixinFunctionRegistry::RegisterExecFunction(UClass* InClass, UFunction* InFunction)
{
	if (InFunction == nullptr || InClass == nullptr)
	{
		return false;
	}

	if (InFunction->HasAnyFunctionFlags(FUNC_Native) &&
		InFunction->GetNativeFunc() != &FCSharpMixinFunctionRegistry::exec)
	{
		return false;
	}

	InFunction->SetNativeFunc(&FCSharpMixinFunctionRegistry::exec);

	InFunction->FunctionFlags |= FUNC_Native;

	if (!InClass->NativeFunctionLookupTable.ContainsByPredicate(
		[InFunction](const FNativeFunctionLookup& InNativeFunctionLookup)
		{
			return InNativeFunctionLookup.Name == InFunction->GetFName();
		}))
	{
		InClass->AddNativeFunction(*InFunction->GetName(), &FCSharpMixinFunctionRegistry::exec);
	}

	return true;
}

void FCSharpMixinFunctionRegistry::RestoreFunctionName(UClass* InClass, UFunction* InFunction, const FName& InName)
{
	if (InClass != nullptr && InFunction != nullptr && InFunction->GetFName() != InName &&
		InClass->FindFunctionByName(InName, EIncludeSuperFlag::ExcludeSuper) == nullptr)
	{
		InFunction->Rename(*InName.ToString(), InClass, REN_DoNotDirty | REN_NonTransactional);
	}
}

UFunction* FCSharpMixinFunctionRegistry::GetOrCreateFunction(UClass* InClass, const FCSharpMixinMember& InMember,
                                                             const FName& InName)
{
	auto Function = InClass->FindFunctionByName(InName, EIncludeSuperFlag::ExcludeSuper);

	if (Function == nullptr)
	{
		Function = InMember.MakeFunction(InName);

		if (Function != nullptr)
		{
			if (const auto OwnerClass = Cast<UClass>(Function->GetOuter());
				OwnerClass != nullptr && GUObjectArray.IsDisregardForGC(OwnerClass))
			{
				Function->AddToRoot();
			}

#if WITH_EDITOR
			FRuntimeFunctionRegistry::Add(Function);
#endif

			RestoreFunctionName(InClass, Function, InName);

			Function->Next = InClass->Children;

			InClass->Children = Function;

			InClass->AddFunctionToFunctionMap(Function, Function->GetFName());
		}
	}

	return Function;
}
