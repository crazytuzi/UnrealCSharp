#pragma once

#include "Reflection/FClassReflection.h"

class FDynamicInterfaceGenerator
{
public:
	static void Generator();

	static void Reset();

#if WITH_EDITOR
	static void CodeAnalysisGenerator();
#endif

	static void Generator(FClassReflection* InClassReflection);

	static bool IsDynamicInterface(const UClass* InClass);

	static FString GetNameSpace(const UClass* InClass);

private:
	static FClassReflection* GetDynamicInterfaceParent(const FClassReflection* InInterface);

	static void BeginGenerator(UClass* InClass, UClass* InParentClass);

	static void ProcessGenerator(FClassReflection* InClassReflection, UClass* InClass);

	static void EndGenerator(UClass* InClass);

	static void GeneratorInterface(const FString& InNameSpace, const FString& InName,
	                               UClass* InClass, UClass* InParentClass,
	                               const TFunction<void(UClass*)>& InProcessGenerator);

	static UClass* GeneratorInterface(UPackage* InOuter, const FString& InNameSpace,
	                                  const FString& InName, UClass* InParentClass);

	static UClass* GeneratorInterface(UPackage* InOuter, const FString& InNameSpace,
	                                  const FString& InName, UClass* InParentClass,
	                                  const TFunction<void(UClass*)>& InProcessGenerator);

	static void GeneratorFunction(const FClassReflection* InClassReflection, UClass* InClass);

private:
	static TMap<UClass*, FString> NamespaceMap;

	static TMap<FString, UClass*> DynamicInterfaceMap;

	static TSet<UClass*> DynamicInterfaceSet;
};
