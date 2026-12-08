#pragma once

#include "CoreMinimal.h"
#include "Mixin/CSharpMixinDelegate.h"
#include "Mixin/ECSharpMixinMemberType.h"
#include "UObject/StrongObjectPtr.h"

class FCSharpMixinDelegateRegistry
{
private:
	class FKey
	{
	public:
		TWeakObjectPtr<UObject> Target;

		ECSharpMixinMemberType Type{ECSharpMixinMemberType::Function};

		FName Name;

		int32 ParamCount{};

		bool operator==(const FKey& InOther) const
		{
			return Target == InOther.Target && Type == InOther.Type &&
				Name == InOther.Name && ParamCount == InOther.ParamCount;
		}

		friend uint32 GetTypeHash(const FKey& InKey)
		{
			return HashCombine(HashCombine(GetTypeHash(InKey.Target), HashCombine(static_cast<uint32>(InKey.Type),
				                               GetTypeHash(InKey.Name))), static_cast<uint32>(InKey.ParamCount));
		}
	};

private:
	FCSharpMixinDelegateRegistry();

public:
	static FCSharpMixinDelegateRegistry& Get();

public:
	UCSharpMixinDelegate* GetOrCreate(UObject* InTarget, ECSharpMixinMemberType InType, const FName& InName,
	                                  int32 InParamCount, uint32 InFunctionHash, uint32 InLayoutHash);

	void Reset();

private:
	void OnPostGarbageCollect();

	TMap<FKey, TStrongObjectPtr<UCSharpMixinDelegate>> MixinDelegates;

	FDelegateHandle OnModuleShutdownDelegateHandle;

	FDelegateHandle OnPostGarbageCollectDelegateHandle;

	FDelegateHandle OnPreExitDelegateHandle;
};
