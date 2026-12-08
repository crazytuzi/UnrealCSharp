#include "Mixin/FCSharpMixinDelegateRegistry.h"
#include "Misc/CoreDelegates.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"
#include "Delegate/FUnrealCSharpModuleDelegates.h"

FCSharpMixinDelegateRegistry::FCSharpMixinDelegateRegistry()
{
	OnModuleShutdownDelegateHandle = FUnrealCSharpModuleDelegates::GetOnModuleShutdown().
		AddRaw(this, &FCSharpMixinDelegateRegistry::Reset);
}

FCSharpMixinDelegateRegistry& FCSharpMixinDelegateRegistry::Get()
{
	static FCSharpMixinDelegateRegistry Registry;

	return Registry;
}

UCSharpMixinDelegate* FCSharpMixinDelegateRegistry::GetOrCreate(
	UObject* InTarget, const ECSharpMixinMemberType InType,
	const FName& InName, const int32 InParamCount,
	const uint32 InFunctionHash, const uint32 InLayoutHash)
{
	if (!OnPostGarbageCollectDelegateHandle.IsValid())
	{
		OnPostGarbageCollectDelegateHandle = FCoreUObjectDelegates::GetPostGarbageCollect().AddRaw(
			this, &FCSharpMixinDelegateRegistry::OnPostGarbageCollect);
	}

	if (!OnPreExitDelegateHandle.IsValid())
	{
		OnPreExitDelegateHandle = FCoreDelegates::OnPreExit.AddRaw(this, &FCSharpMixinDelegateRegistry::Reset);
	}

	const FKey Key{InTarget, InType, InName, InParamCount};

	if (const auto FoundDelegate = MixinDelegates.Find(Key))
	{
		if (const auto Delegate = FoundDelegate->Get(); Delegate != nullptr && Delegate->Target.IsValid())
		{
			Delegate->FunctionHash = InFunctionHash;

			Delegate->LayoutHash = InLayoutHash;

			return Delegate;
		}

		MixinDelegates.Remove(Key);
	}

	const auto MixinDelegate = NewObject<UCSharpMixinDelegate>(GetTransientPackage(), NAME_None, RF_Transient);

	MixinDelegate->Target = InTarget;

	MixinDelegate->Type = InType;

	MixinDelegate->Name = InName;

	MixinDelegate->ParamCount = InParamCount;

	MixinDelegate->FunctionHash = InFunctionHash;

	MixinDelegate->LayoutHash = InLayoutHash;

	MixinDelegates.Add(Key, TStrongObjectPtr(MixinDelegate));

	return MixinDelegate;
}

void FCSharpMixinDelegateRegistry::Reset()
{
	if (OnModuleShutdownDelegateHandle.IsValid())
	{
		FUnrealCSharpModuleDelegates::GetOnModuleShutdown().Remove(OnModuleShutdownDelegateHandle);

		OnModuleShutdownDelegateHandle.Reset();
	}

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

	MixinDelegates.Empty();
}

void FCSharpMixinDelegateRegistry::OnPostGarbageCollect()
{
	for (auto Iterator = MixinDelegates.CreateIterator(); Iterator; ++Iterator)
	{
		if (!Iterator.Key().Target.IsValid() || !Iterator.Value().IsValid())
		{
			Iterator.RemoveCurrent();
		}
	}
}
