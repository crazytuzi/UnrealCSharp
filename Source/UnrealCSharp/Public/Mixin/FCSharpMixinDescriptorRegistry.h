#pragma once

#include "CoreMinimal.h"
#include "Mixin/FCSharpMixinMember.h"

class FCSharpMixinDescriptor;

class FCSharpMixinDescriptorRegistry
{
private:
	struct FKey
	{
		bool operator==(const FKey& InOther) const
		{
			return Class == InOther.Class && Type == InOther.Type &&
				Name == InOther.Name && ParamCount == InOther.ParamCount;
		}

		friend uint32 GetTypeHash(const FKey& InKey)
		{
			return HashCombine(HashCombine(GetTypeHash(InKey.Class), HashCombine(static_cast<uint32>(InKey.Type),
				                               GetTypeHash(InKey.Name))), static_cast<uint32>(InKey.ParamCount));
		}

		TWeakObjectPtr<UClass> Class;

		ECSharpMixinMemberType Type{ECSharpMixinMemberType::Function};

		FName Name;

		int32 ParamCount{};
	};

private:
	FCSharpMixinDescriptorRegistry();

public:
	static FCSharpMixinDescriptorRegistry& Get();

public:
	FCSharpMixinDescriptor* GetDescriptor(UClass* InClass, ECSharpMixinMemberType InType, const FName& InName,
	                                      int32 InParamCount);

	void Reset();

	void Deinitialize();

private:
	void OnUnrealCSharpModuleActive();

	void OnUnrealCSharpModuleInActive();

	void OnPostGarbageCollect();

private:
	TMap<FKey, TUniquePtr<FCSharpMixinDescriptor>> MixinDescriptors;

	FDelegateHandle OnUnrealCSharpModuleActiveDelegateHandle;

	FDelegateHandle OnUnrealCSharpModuleInActiveDelegateHandle;

	FDelegateHandle OnModuleShutdownDelegateHandle;

	FDelegateHandle OnPostGarbageCollectDelegateHandle;
};
