#pragma once

#include "Reflection/Class/FClassDescriptor.h"
#include "Reflection/Function/FCSharpFunctionRegister.h"

class FCSharpFunctionDescriptor;
class FUnrealFunctionDescriptor;

class UNREALCSHARP_API FClassRegistry
{
public:
	FClassRegistry();

	~FClassRegistry();

public:
	void Initialize();

	void Deinitialize();

public:
	FClassDescriptor* GetClassDescriptor(const UStruct* InStruct) const;

	FClassDescriptor* GetClassDescriptor(const FName& InClassName) const;

	FClassDescriptor* AddClassDescriptor(UStruct* InStruct);

	static void AddClassConstructor(UClass* InClass);

	void RemoveClassDescriptor(const UStruct* InStruct);

	template <typename T>
	auto GetFunctionDescriptor(uint32 InFunctionHash) -> T*;

	template <typename T>
	auto GetOrAddFunctionDescriptor(const uint32 InFunctionHash) -> T*;

	FPropertyDescriptor* GetOrAddPropertyDescriptor(uint32 InPropertyHash);

	template <typename T>
	void AddFunctionDescriptor(uint32 InFunctionHash, T* InFunctionDescriptor);

	template <typename T, typename... Args>
	auto AddFunctionHash(uint32 InFunctionHash, Args&&... InArgs) -> void;

	void RemoveFunctionDescriptor(uint32 InFunctionHash);

	void AddPropertyHash(uint32 InPropertyHash, FClassDescriptor* InClassDescriptor, FProperty* InProperty);

	void RemovePropertyDescriptor(uint32 InPropertyHash);

private:
	static void ClassConstructor(const FObjectInitializer& InObjectInitializer);

private:
	TMap<TWeakObjectPtr<const UStruct>, FClassDescriptor*> ClassDescriptorMap;

	TMap<uint32, TTuple<FClassDescriptor*, FProperty*>> PropertyHashMap;

	TMap<uint32, FPropertyDescriptor*> PropertyDescriptorMap;

	TMap<uint32, TTuple<FClassDescriptor*, UFunction*, TSharedPtr<FCSharpFunctionRegister>>> CSharpFunctionHashMap;

	TMap<uint32, TTuple<FClassDescriptor*, UFunction*>> UnrealFunctionHashMap;

	TMap<uint32, FCSharpFunctionDescriptor*> CSharpFunctionDescriptorMap;

	TMap<uint32, FUnrealFunctionDescriptor*> UnrealFunctionDescriptorMap;

	static TMap<TWeakObjectPtr<UClass>, UClass::ClassConstructorType> ClassConstructorMap;

	static FCriticalSection CriticalSection;
};

#include "FClassRegistry.inl"
