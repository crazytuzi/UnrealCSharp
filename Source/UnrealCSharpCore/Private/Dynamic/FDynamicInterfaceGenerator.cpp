#include "Dynamic/FDynamicInterfaceGenerator.h"
#include "Bridge/FTypeBridge.h"
#include "Common/FUnrealCSharpFunctionLibrary.h"
#include "CoreMacro/Macro.h"
#include "Dynamic/FDynamicGeneratorCore.h"
#include "Reflection/FReflectionRegistry.h"
#if WITH_EDITOR
#include "BlueprintActionDatabase.h"
#endif
#include "UEVersion.h"

TMap<UClass*, FString> FDynamicInterfaceGenerator::NamespaceMap;

TMap<FString, UClass*> FDynamicInterfaceGenerator::DynamicInterfaceMap;

TSet<UClass*> FDynamicInterfaceGenerator::DynamicInterfaceSet;

void FDynamicInterfaceGenerator::Generator()
{
	FDynamicGeneratorCore::Generator(FReflectionRegistry::Get().GetUInterfaceAttributeClass(),
	                                 [](FClassReflection* InClassReflection)
	                                 {
		                                 if (InClassReflection == nullptr)
		                                 {
			                                 return;
		                                 }

		                                 if (!InClassReflection->IsClass())
		                                 {
			                                 return;
		                                 }

		                                 const auto NameSpace = InClassReflection->GetNameSpace();

		                                 const auto ClassName = InClassReflection->GetName();

		                                 auto Node = FDynamicDependencyGraph::FNode(
			                                 ClassName, [NameSpace, ClassName]()
			                                 {
				                                 Generator(FReflectionRegistry::Get().GetClass(NameSpace, ClassName));
			                                 });

		                                 if (const auto ParentInterface =
			                                 GetDynamicInterfaceParent(InClassReflection))
		                                 {
			                                 if (const auto ParentUInterface =
				                                 FDynamicGeneratorCore::IInterfaceToUInterface(ParentInterface))
			                                 {
				                                 Node.Dependency(FDynamicDependencyGraph::FDependency{
					                                 ParentUInterface->GetName(), false
				                                 });
			                                 }
		                                 }

		                                 FDynamicGeneratorCore::GeneratorFunction(
			                                 FDynamicGeneratorCore::UInterfaceToIInterface(InClassReflection),
			                                 Node);

		                                 FDynamicGeneratorCore::AddNode(Node);
	                                 });
}

void FDynamicInterfaceGenerator::Reset()
{
	for (const auto Class : DynamicInterfaceSet)
	{
		if (Class != nullptr)
		{
			Class->RemoveFromRoot();

			Class->MarkAsGarbage();
		}
	}

	DynamicInterfaceSet.Empty();

	DynamicInterfaceMap.Empty();

	NamespaceMap.Empty();
}

#if WITH_EDITOR
void FDynamicInterfaceGenerator::CodeAnalysisGenerator()
{
	const auto IInterfacePrefix =
		FUnrealCSharpFunctionLibrary::GetFullInterface(UInterface::StaticClass()).Left(1);

	const auto UInterfacePrefix = INTERFACE_PREFIX;

	FDynamicGeneratorCore::CodeAnalysisGenerator(DYNAMIC_INTERFACE,
	                                             [&](const FString& InNameSpace, const FString& InName)
	                                             {
		                                             const auto Suffix = InName.RightChop(IInterfacePrefix.Len());

		                                             const auto UInterfaceName = InName.StartsWith(IInterfacePrefix)
				                                             ? FString::Printf(TEXT("%s%s"), UInterfacePrefix, *Suffix)
				                                             : InName;

		                                             if (!DynamicInterfaceMap.Contains(UInterfaceName))
		                                             {
			                                             GeneratorInterface(FDynamicGeneratorCore::GetOuter(),
			                                                                InNameSpace,
			                                                                UInterfaceName,
			                                                                UInterface::StaticClass());
		                                             }
	                                             });
}
#endif

void FDynamicInterfaceGenerator::Generator(FClassReflection* InClassReflection)
{
	if (InClassReflection == nullptr)
	{
		return;
	}

	if (!InClassReflection->IsClass())
	{
		return;
	}

	const auto ClassName = InClassReflection->GetName();

	const auto ClassNamespace = InClassReflection->GetNameSpace();

	const auto Outer = FDynamicGeneratorCore::GetOuter();

	UClass* ParentClass{};

	if (const auto ParentInterface = GetDynamicInterfaceParent(InClassReflection))
	{
		ParentClass = LoadClass<UInterface>(nullptr, *ParentInterface->GetPathName());
	}

	if (ParentClass == nullptr)
	{
		if (const auto Parent = InClassReflection->GetParent())
		{
			ParentClass = LoadClass<UInterface>(nullptr, *Parent->GetPathName());
		}
	}

#if WITH_EDITOR
	UClass* OldClass{};

	if (DynamicInterfaceMap.Contains(ClassName))
	{
		OldClass = DynamicInterfaceMap[ClassName];

		DynamicInterfaceMap.Remove(ClassName);

		DynamicInterfaceSet.Remove(OldClass);

		NamespaceMap.Remove(OldClass);

		OldClass->Rename(
			*MakeUniqueObjectName(
				OldClass->GetOuter(),
				OldClass->GetClass(),
				*FDynamicGeneratorCore::DynamicReInstanceBaseName())
			.ToString(),
			nullptr,
			REN_DontCreateRedirectors);
	}
#endif

	GeneratorInterface(Outer, ClassNamespace, ClassName, ParentClass,
	                   [InClassReflection](UClass* InInterface)
	                   {
		                   ProcessGenerator(InClassReflection, InInterface);
	                   });

#if WITH_EDITOR
	if (OldClass != nullptr)
	{
		OldClass->RemoveFromRoot();
	}
#endif

	FDynamicGeneratorCore::Completed(ClassName);
}

bool FDynamicInterfaceGenerator::IsDynamicInterface(const UClass* InClass)
{
	return DynamicInterfaceSet.Contains(InClass);
}

FString FDynamicInterfaceGenerator::GetNameSpace(const UClass* InClass)
{
	const auto FoundNameSpace = NamespaceMap.Find(InClass);

	return FoundNameSpace != nullptr ? *FoundNameSpace : FString{};
}

FClassReflection* FDynamicInterfaceGenerator::GetDynamicInterfaceParent(const FClassReflection* InInterface)
{
	if (const auto IInterfaceReflection = FDynamicGeneratorCore::UInterfaceToIInterface(InInterface))
	{
		const auto UInterfaceReflection = FReflectionRegistry::Get().GetClass(UInterface::StaticClass());

		for (const auto Interface : IInterfaceReflection->GetInterfaces())
		{
			if (Interface != nullptr && Interface != UInterfaceReflection &&
				Interface->HasAttribute(FReflectionRegistry::Get().GetUInterfaceAttributeClass()))
			{
				return Interface;
			}
		}
	}

	return nullptr;
}

void FDynamicInterfaceGenerator::BeginGenerator(UClass* InClass, UClass* InParentClass)
{
	if (InParentClass != nullptr)
	{
		InClass->PropertyLink = InParentClass->PropertyLink;

		InClass->ClassWithin = InParentClass->ClassWithin;

		InClass->ClassConfigName = InParentClass->ClassConfigName;

		InClass->SetSuperStruct(InParentClass);

#if UE_U_CLASS_ADD_REFERENCED_OBJECTS
		InClass->ClassAddReferencedObjects = InParentClass->ClassAddReferencedObjects;
#endif

		InClass->ClassCastFlags |= InParentClass->ClassCastFlags;
	}

	InClass->ClassFlags |= CLASS_Abstract | CLASS_Native | CLASS_Interface;
}

void FDynamicInterfaceGenerator::ProcessGenerator(FClassReflection* InClassReflection, UClass* InClass)
{
	FDynamicGeneratorCore::SetFlags(InClassReflection, InClass);

	GeneratorFunction(InClassReflection, InClass);
}

void FDynamicInterfaceGenerator::EndGenerator(UClass* InClass)
{
	InClass->ClearInternalFlags(EInternalObjectFlags::Native);

	InClass->Bind();

	InClass->StaticLink(true);

	InClass->AssembleReferenceTokenStream();

	FUnrealCSharpFunctionLibrary::SetClassDefaultObject(InClass);

	(*InClass->ClassConstructor)(FObjectInitializer(InClass->GetDefaultObject(false),
	                                                InClass->GetSuperClass()->GetDefaultObject(),
	                                                EObjectInitializerOptions::None));

	InClass->SetInternalFlags(EInternalObjectFlags::Native);

#if WITH_EDITOR
	if (GEditor)
	{
		FBlueprintActionDatabase& ActionDatabase = FBlueprintActionDatabase::Get();

		ActionDatabase.ClearAssetActions(InClass);

		ActionDatabase.RefreshClassActions(InClass);
	}
#endif

#if UE_NOTIFY_REGISTRATION_EVENT
#if !WITH_EDITOR
	NotifyRegistrationEvent(*InClass->GetDefaultObject(false)->GetPackage()->GetName(),
	                        *InClass->GetDefaultObject(false)->GetName(),
	                        ENotifyRegistrationType::NRT_ClassCDO,
	                        ENotifyRegistrationPhase::NRP_Finished,
	                        nullptr,
	                        false,
	                        InClass->GetDefaultObject(false));


	NotifyRegistrationEvent(*InClass->GetPackage()->GetName(),
	                        *InClass->GetName(),
	                        ENotifyRegistrationType::NRT_Class,
	                        ENotifyRegistrationPhase::NRP_Finished,
	                        nullptr,
	                        false,
	                        InClass);
#endif
#endif
}

void FDynamicInterfaceGenerator::GeneratorInterface(const FString& InNameSpace, const FString& InName,
                                                    UClass* InClass, UClass* InParentClass,
                                                    const TFunction<void(UClass*)>& InProcessGenerator)
{
	NamespaceMap.Add(InClass, InNameSpace);

	DynamicInterfaceMap.Add(InName, InClass);

	DynamicInterfaceSet.Add(InClass);

	BeginGenerator(InClass, InParentClass);

	InProcessGenerator(InClass);

	EndGenerator(InClass);
}

UClass* FDynamicInterfaceGenerator::GeneratorInterface(UPackage* InOuter, const FString& InNameSpace,
                                                       const FString& InName, UClass* InParentClass)
{
	return GeneratorInterface(InOuter, InNameSpace, InName, InParentClass,
	                          [](UClass* InClass)
	                          {
	                          });
}

UClass* FDynamicInterfaceGenerator::GeneratorInterface(UPackage* InOuter, const FString& InNameSpace,
                                                       const FString& InName, UClass* InParentClass,
                                                       const TFunction<void(UClass*)>& InProcessGenerator)
{
	const auto Class = NewObject<UClass>(InOuter, *InName.RightChop(1), RF_Public);

	Class->AddToRoot();

	GeneratorInterface(InNameSpace, InName, Class, InParentClass, InProcessGenerator);

	return Class;
}

void FDynamicInterfaceGenerator::GeneratorFunction(const FClassReflection* InClassReflection, UClass* InClass)
{
	FDynamicGeneratorCore::GeneratorFunction(FDynamicGeneratorCore::UInterfaceToIInterface(InClassReflection),
	                                         InClass,
	                                         [](FMethodReflection* InMethodReflection, const UFunction* InFunction)
	                                         {
		                                         InFunction->SetInternalFlags(EInternalObjectFlags::Native);
	                                         });
}
