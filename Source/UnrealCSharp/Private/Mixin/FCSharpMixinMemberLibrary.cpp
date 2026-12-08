#include "Mixin/FCSharpMixinMemberLibrary.h"
#include "UObject/Package.h"
#include "Mixin/ECSharpMixinMemberType.h"
#include "Mixin/FCSharpMixinProperty.h"
#include "Mixin/FCSharpMixinFunction.h"
#include "Bridge/FTypeBridge.h"
#include "Domain/Script/IScriptDomain.h"
#include "Dynamic/FDynamicGenerator.h"
#include "Dynamic/FDynamicGeneratorCore.h"
#include "CoreMacro/Macro.h"
#include "CoreMacro/PropertyMacro.h"
#include "Macro/MixinMacro.h"
#include "Reflection/FClassReflection.h"
#include "Reflection/FReflectionRegistry.h"
#include "Reflection/FMethodReflection.h"
#include "Reflection/FPropertyReflection.h"
#include "UnrealCSharpCore.h"
#include "UEVersion.h"
#if UE_F_OPTIONAL_PROPERTY
#include "UObject/PropertyOptional.h"
#endif

bool FCSharpMixinMemberLibrary::IsScriptDomainInitialized()
{
	const auto ScriptDomain = IScriptDomain::Get();

	return ScriptDomain != nullptr && ScriptDomain->IsInitialized();
}

bool FCSharpMixinMemberLibrary::IsRuntimeAvailable()
{
	return IsScriptDomainInitialized() && FUnrealCSharpCoreModule::Get().IsLoaded();
}

bool FCSharpMixinMemberLibrary::IsBlueprintCallable(const FMethodReflection* InMethod)
{
	if (InMethod != nullptr && InMethod->IsUFunction() && !InMethod->IsStatic())
	{
		return InMethod->HasAttribute(FReflectionRegistry::Get().GetBlueprintCallableAttributeClass()) ||
			InMethod->HasAttribute(FReflectionRegistry::Get().GetBlueprintPureAttributeClass());
	}

	return false;
}

bool FCSharpMixinMemberLibrary::IsBlueprintPure(const FMethodReflection* InMethod)
{
	return InMethod != nullptr && InMethod->HasAttribute(FReflectionRegistry::Get().GetBlueprintPureAttributeClass());
}

bool FCSharpMixinMemberLibrary::IsBlueprintReadable(const FPropertyReflection* InProperty)
{
	if (InProperty != nullptr && InProperty->IsUProperty())
	{
		return InProperty->HasAttribute(FReflectionRegistry::Get().GetBlueprintReadOnlyAttributeClass()) ||
			InProperty->HasAttribute(FReflectionRegistry::Get().GetBlueprintReadWriteAttributeClass());
	}

	return false;
}

bool FCSharpMixinMemberLibrary::IsBlueprintWritable(const FPropertyReflection* InProperty)
{
	return InProperty != nullptr && InProperty->IsUProperty() &&
		InProperty->HasAttribute(FReflectionRegistry::Get().GetBlueprintReadWriteAttributeClass());
}

FClassReflection* FCSharpMixinMemberLibrary::GetOverrideClassReflection(UClass* InClass)
{
	if (InClass != nullptr && !InClass->IsChildOf<UInterface>() && !FDynamicGenerator::IsDynamicClass(InClass))
	{
		if (const auto ClassReflection = FReflectionRegistry::Get().GetClass(TWeakObjectPtr<UField>(InClass));
			ClassReflection != nullptr && ClassReflection->IsOverride())
		{
			return ClassReflection;
		}
	}

	return nullptr;
}

TUniquePtr<FCSharpMixinMember> FCSharpMixinMemberLibrary::FindMember(
	FClassReflection* InClassReflection, UClass* InOwnerClass, const ECSharpMixinMemberType InType,
	const FName& InName, const int32 InParamCount)
{
	return InType == ECSharpMixinMemberType::Function
		       ? TUniquePtr<FCSharpMixinMember>(
			       FindFunction(InClassReflection, InOwnerClass, InName, InParamCount))
		       : TUniquePtr<FCSharpMixinMember>(
			       FindProperty(InClassReflection, InOwnerClass,
			                    InType == ECSharpMixinMemberType::PropertySet, InName));
}

TUniquePtr<FCSharpMixinProperty> FCSharpMixinMemberLibrary::FindProperty(
	UClass* InClass, const ECSharpMixinMemberType InType, const FName& InName)
{
	const auto bIsSetter = InType == ECSharpMixinMemberType::PropertySet;

	for (auto Class = InClass; Class != nullptr; Class = Class->GetSuperClass())
	{
		if (const auto ClassReflection = GetOverrideClassReflection(Class))
		{
			if (auto Property = FindProperty(ClassReflection, Class, bIsSetter, InName);
				Property.IsValid())
			{
				return Property;
			}
		}
	}

	return nullptr;
}

TUniquePtr<FCSharpMixinFunction> FCSharpMixinMemberLibrary::FindFunction(
	UClass* InClass, const FName& InName, const int32 InParamCount)
{
	for (auto Class = InClass; Class != nullptr; Class = Class->GetSuperClass())
	{
		if (const auto ClassReflection = GetOverrideClassReflection(Class))
		{
			if (auto Function = FindFunction(ClassReflection, Class, InName, InParamCount);
				Function.IsValid())
			{
				return Function;
			}
		}
	}

	return nullptr;
}

void FCSharpMixinMemberLibrary::ForEachBlueprintMember(
	FClassReflection* InClassReflection, UClass* InOwnerClass,
	const TFunctionRef<void(const FCSharpMixinMember&)>& InFunction)
{
	if (InClassReflection != nullptr)
	{
		for (const auto& [PLACEHOLDER, Methods] : InClassReflection->GetMethods())
		{
			for (const auto Method : Methods)
			{
				if (IsBlueprintCallable(Method))
				{
					const FCSharpMixinFunction Function(InClassReflection, InOwnerClass, Method);

					InFunction(Function);

					break;
				}
			}
		}

		for (const auto& [PLACEHOLDER, PropertyReflection] : InClassReflection->GetProperties())
		{
			if (IsBlueprintReadable(PropertyReflection))
			{
				const FCSharpMixinProperty Property(InClassReflection, InOwnerClass, PropertyReflection, false);

				InFunction(Property);

				if (IsBlueprintWritable(PropertyReflection))
				{
					const FCSharpMixinProperty
						SetterProperty(InClassReflection, InOwnerClass, PropertyReflection, true);

					InFunction(SetterProperty);
				}
			}
		}
	}
}

UFunction* FCSharpMixinMemberLibrary::MakeFunction(const FCSharpMixinFunction& InFunction, const FName& InBaseName)
{
	UFunction* Function{};

	if (InFunction.IsValid() && InFunction.Method != nullptr)
	{
		const auto Method = InFunction.Method;

		Function = MakeFunction(InFunction.GetOwnerClass(), InBaseName, Method, [Method](UFunction* InFunction)
		{
			auto bSucceeded = true;

			if (const auto Return = Method->GetReturn(); Return != nullptr && !IsVoidReturn(Return))
			{
				bSucceeded &= AddParam(InFunction, Return, TEXT("ReturnValue"),
				                       CPF_Parm | CPF_OutParm | CPF_ReturnParm);
			}

			const auto& Params = Method->GetParams();

			for (auto Index = Params.Num() - 1; Index >= 0; --Index)
			{
				const auto Param = Params[Index];

				const auto Flags = Param->IsRef() ? CPF_Parm | CPF_OutParm | CPF_ReferenceParm : CPF_Parm;

				bSucceeded &= AddParam(InFunction, Param->GetReflectionType(), FName(*Param->GetName()), Flags);
			}

			return bSucceeded;
		});
	}

	return Function;
}

UFunction* FCSharpMixinMemberLibrary::MakeFunction(const FCSharpMixinProperty& InProperty, const FName& InBaseName)
{
	UFunction* Function{};

	if (InProperty.IsValid() && InProperty.Property != nullptr)
	{
		const auto Property = InProperty.Property;

		const auto bIsSetter = InProperty.bIsSetter;

		Function = MakeFunction(InProperty.GetOwnerClass(), InBaseName, Property,
		                        [Property, bIsSetter](UFunction* InFunction)
		                        {
			                        auto bSucceeded = true;

			                        if (bIsSetter)
			                        {
				                        bSucceeded &= AddParam(InFunction, Property->GetReflectionType(), TEXT("Value"),
				                                               CPF_Parm);

				                        InFunction->FunctionFlags |= FUNC_BlueprintCallable;
			                        }
			                        else
			                        {
				                        bSucceeded &= AddParam(InFunction, Property->GetReflectionType(),
				                                               TEXT("ReturnValue"),
				                                               CPF_Parm | CPF_OutParm | CPF_ReturnParm);

				                        InFunction->FunctionFlags |= FUNC_BlueprintPure | FUNC_BlueprintCallable;
			                        }

			                        return bSucceeded;
		                        });
	}

	return Function;
}

void FCSharpMixinMemberLibrary::DestroyFunction(UFunction* InFunction)
{
	if (InFunction != nullptr)
	{
		InFunction->RemoveFromRoot();

		InFunction->MarkAsGarbage();
	}
}

uint32 FCSharpMixinMemberLibrary::GetFunctionHash(const UFunction* InFunction)
{
	uint32 Hash = 0;

	if (InFunction != nullptr)
	{
		for (TFieldIterator<FProperty> Iterator(InFunction); Iterator && (Iterator->PropertyFlags & CPF_Parm);
		     ++Iterator)
		{
			Hash = HashCombine(Hash, GetTypeHash(Iterator->GetName()));

			Hash = HashCombine(Hash, GetPropertyTypeHash(*Iterator));

			Hash = HashCombine(Hash, static_cast<uint32>(Iterator->PropertyFlags &
				                   (CPF_OutParm | CPF_ReferenceParm | CPF_ConstParm | CPF_ReturnParm)));
		}
	}

	return Hash;
}

uint32 FCSharpMixinMemberLibrary::GetFunctionLayoutHash(const UFunction* InFunction)
{
	uint32 Hash = 0;

	if (InFunction != nullptr)
	{
		if (const auto ReturnProperty = InFunction->GetReturnProperty())
		{
			Hash = HashCombine(Hash, GetPropertyTypeHash(ReturnProperty));
		}

		auto ParamCount = 0;

		for (TFieldIterator<FProperty> Iterator(InFunction); Iterator && (Iterator->PropertyFlags & CPF_Parm);
		     ++Iterator)
		{
			if (Iterator->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				continue;
			}

			++ParamCount;

			Hash = HashCombine(Hash, GetPropertyTypeHash(*Iterator));
		}

		Hash = HashCombine(Hash, static_cast<uint32>(ParamCount));

		Hash = HashCombine(Hash, static_cast<uint32>(InFunction->ParmsSize));
	}

	return Hash;
}

TUniquePtr<FMethodReflection> FCSharpMixinMemberLibrary::MakeAccessorMethod(const FCSharpMixinProperty& InProperty)
{
	TUniquePtr<FMethodReflection> AccessorMethod;

	if (InProperty.IsValid() && InProperty.Property != nullptr)
	{
		if (const auto ScriptDomain = IScriptDomain::Get())
		{
			const auto bIsSet = InProperty.bIsSetter;

			const auto Name = (bIsSet ? PROPERTY_SET_PREFIX : MIXIN_PROPERTY_GETTER_PREFIX) +
				InProperty.Property->GetName();

			const auto ParamCount = bIsSet ? 1 : 0;

			const auto ManagedMethod = ScriptDomain->GetMethod(InProperty.GetClassReflection()->GetManagedClass(),
			                                                   Name, ParamCount);

			if (IManagedHandleIsValid(ManagedMethod))
			{
				TArray<FParamReflection*> Params;

				if (bIsSet)
				{
					Params.Add(new FParamReflection(TEXT("Value"), false, InProperty.Property->GetReflectionType()));
				}

				AccessorMethod = MakeUnique<FMethodReflection>(Name, ParamCount, ManagedMethod, false,
				                                               bIsSet
					                                               ? nullptr
					                                               : InProperty.Property->GetReflectionType(),
				                                               Params, TSet<FClassReflection*>(),
				                                               TMap<FClassReflection*, TArray<FString>>());
			}
		}
	}

	return AccessorMethod;
}

UFunction* FCSharpMixinMemberLibrary::MakeFunction(UClass* InOwnerClass, const FName& InBaseName,
                                                   FReflection* InReflection,
                                                   const TFunctionRef<bool(UFunction*)>& InAddParams)
{
	const auto Outer = InOwnerClass != nullptr ? static_cast<UObject*>(InOwnerClass) : GetTransientPackage();

	const auto Function = NewObject<UFunction>(
		Outer, MakeUniqueObjectName(Outer, UFunction::StaticClass(), InBaseName), RF_Public | RF_Transient);

	return FinishFunction(Function, InReflection, InAddParams(Function));
}

bool FCSharpMixinMemberLibrary::AddParam(UFunction* InFunction, FClassReflection* InType,
                                         const FName& InName, const EPropertyFlags InFlags)
{
	if (const auto Property = FTypeBridge::Factory(InType, InFunction, InName, RF_Public | RF_Transient))
	{
		Property->SetPropertyFlags(InFlags);

		InFunction->AddCppProperty(Property);

		if (Property->HasAnyPropertyFlags(CPF_OutParm))
		{
			InFunction->FunctionFlags |= FUNC_HasOutParms;
		}

		return true;
	}

	return false;
}

UFunction* FCSharpMixinMemberLibrary::FinishFunction(UFunction* InFunction, FReflection* InReflection,
                                                     const bool bInSucceeded)
{
	UFunction* Function{};

	if (InFunction != nullptr)
	{
		if (bInSucceeded)
		{
			InFunction->FunctionFlags |= FUNC_Public;

			InFunction->FunctionFlags &= ~FUNC_Native;

			InFunction->StaticLink(true);

			FDynamicGeneratorCore::SetFlags(InFunction, InReflection);

			Function = InFunction;
		}
		else
		{
			DestroyFunction(InFunction);
		}
	}

	return Function;
}

uint32 FCSharpMixinMemberLibrary::GetPropertyTypeHash(const FProperty* InProperty)
{
	uint32 Hash = 0;

	if (InProperty != nullptr)
	{
		Hash = GetTypeHash(InProperty->GetClass()->GetName());

		Hash = HashCombine(Hash, static_cast<uint32>(InProperty->GetSize()));

		if (const auto ArrayProperty = CastField<FArrayProperty>(InProperty))
		{
			Hash = HashCombine(Hash, GetPropertyTypeHash(ArrayProperty->Inner));
		}
		else if (const auto SetProperty = CastField<FSetProperty>(InProperty))
		{
			Hash = HashCombine(Hash, GetPropertyTypeHash(SetProperty->ElementProp));
		}
		else if (const auto MapProperty = CastField<FMapProperty>(InProperty))
		{
			Hash = HashCombine(Hash, GetPropertyTypeHash(MapProperty->KeyProp));

			Hash = HashCombine(Hash, GetPropertyTypeHash(MapProperty->ValueProp));
		}
		else if (const auto StructProperty = CastField<FStructProperty>(InProperty))
		{
			Hash = HashCombine(Hash, GetTypeHash(GetPathNameSafe(StructProperty->Struct)));
		}
		else if (const auto ObjectProperty = CastField<FObjectPropertyBase>(InProperty))
		{
			Hash = HashCombine(Hash, GetTypeHash(GetPathNameSafe(ObjectProperty->PropertyClass)));
		}
		else if (const auto InterfaceProperty = CastField<FInterfaceProperty>(InProperty))
		{
			Hash = HashCombine(Hash, GetTypeHash(GetPathNameSafe(InterfaceProperty->InterfaceClass)));
		}
		else if (const auto ByteProperty = CastField<FByteProperty>(InProperty))
		{
			if (ByteProperty->Enum != nullptr)
			{
				Hash = HashCombine(Hash, GetTypeHash(ByteProperty->Enum->GetPathName()));
			}
		}
		else if (const auto EnumProperty = CastField<FEnumProperty>(InProperty))
		{
			Hash = HashCombine(Hash, GetTypeHash(GetPathNameSafe(EnumProperty->GetEnum())));
		}
		else if (const auto DelegateProperty = CastField<FDelegateProperty>(InProperty))
		{
			Hash = HashCombine(Hash, GetTypeHash(GetPathNameSafe(DelegateProperty->SignatureFunction)));
		}
		else if (const auto MulticastDelegateProperty = CastField<FMulticastDelegateProperty>(InProperty))
		{
			Hash = HashCombine(Hash, GetTypeHash(GetPathNameSafe(MulticastDelegateProperty->SignatureFunction)));
		}
#if UE_F_OPTIONAL_PROPERTY
		else if (const auto OptionalProperty = CastField<FOptionalProperty>(InProperty))
		{
			Hash = HashCombine(Hash, GetPropertyTypeHash(OptionalProperty->GetValueProperty()));
		}
#endif
	}

	return Hash;
}

bool FCSharpMixinMemberLibrary::IsVoidReturn(const FClassReflection* InReturn)
{
	return InReturn != nullptr && InReturn == FReflectionRegistry::Get().GetVoidClass();
}

TUniquePtr<FCSharpMixinProperty> FCSharpMixinMemberLibrary::FindProperty(
	FClassReflection* InClassReflection, UClass* InOwnerClass, const bool bIsSetter, const FName& InName)
{
	TUniquePtr<FCSharpMixinProperty> Property;

	if (InClassReflection != nullptr)
	{
		if (const auto PropertyReflection = InClassReflection->GetProperty(InName.ToString());
			bIsSetter ? IsBlueprintWritable(PropertyReflection) : IsBlueprintReadable(PropertyReflection))
		{
			Property = MakeUnique<FCSharpMixinProperty>(InClassReflection, InOwnerClass, PropertyReflection, bIsSetter);
		}
	}

	return Property;
}

TUniquePtr<FCSharpMixinFunction> FCSharpMixinMemberLibrary::FindFunction(
	FClassReflection* InClassReflection, UClass* InOwnerClass, const FName& InName, const int32 InParamCount)
{
	TUniquePtr<FCSharpMixinFunction> Function;

	if (InClassReflection != nullptr)
	{
		const auto Name = InName.ToString();

		const auto& DeclaredMethods = InClassReflection->GetMethods();

		if (const auto FoundMethods = DeclaredMethods.Find(TTuple<FString, int32>(Name, InParamCount)))
		{
			for (const auto Method : *FoundMethods)
			{
				if (IsBlueprintCallable(Method))
				{
					Function = MakeUnique<FCSharpMixinFunction>(InClassReflection, InOwnerClass, Method);

					break;
				}
			}
		}

		if (!Function.IsValid())
		{
			TArray<FMethodReflection*, TInlineAllocator<1>> Candidates;

			for (const auto& [Pair, Methods] : DeclaredMethods)
			{
				if (Pair.Get<0>() != Name)
				{
					continue;
				}

				for (const auto Method : Methods)
				{
					if (IsBlueprintCallable(Method))
					{
						Candidates.Add(Method);
					}
				}
			}

			if (Candidates.Num() == 1)
			{
				Function = MakeUnique<FCSharpMixinFunction>(InClassReflection, InOwnerClass, Candidates[0]);
			}
		}
	}

	return Function;
}
