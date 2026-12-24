#include "Reflection/Function/FCSharpMixinDescriptor.h"
#include "UObject/Script.h"
#include "UObject/Class.h"
#include "UObject/FieldPath.h"
#include "UObject/SoftObjectPtr.h"
#include "Environment/FCSharpEnvironment.h"
#include "Mixin/FCSharpMixinMemberLibrary.h"
#include "Reflection/Property/FPropertyDescriptor.h"
#include "UEVersion.h"

FCSharpMixinDescriptor::FCSharpMixinDescriptor(const FMethodReflection* InMethod, UFunction* InFunction,
                                               TUniquePtr<FMethodReflection>&& InAccessorMethod,
                                               const bool bInNeedFreeFunction) :
	Super(InFunction,
	      FFunctionParamBufferAllocatorFactory::Factory<FFunctionParamPoolBufferAllocator>(InFunction)),
	FunctionHash(FCSharpMixinMemberLibrary::GetFunctionHash(InFunction)),
	FunctionLayoutHash(FCSharpMixinMemberLibrary::GetFunctionLayoutHash(InFunction)),
	Method(InMethod),
	AccessorMethod(MoveTemp(InAccessorMethod)),
	bNeedFreeFunction(bInNeedFreeFunction)
{
	if (Method == nullptr)
	{
		Method = AccessorMethod.Get();
	}

	if (const auto FoundFunction = Function.Get(); FoundFunction != nullptr && bNeedFreeFunction)
	{
		FoundFunction->AddToRoot();
	}
}

FCSharpMixinDescriptor::~FCSharpMixinDescriptor()
{
	const auto FoundFunction = Function.Get();

	Super::Deinitialize();

	if (bNeedFreeFunction)
	{
		FCSharpMixinMemberLibrary::DestroyFunction(FoundFunction);
	}
}

void FCSharpMixinDescriptor::CallCSharp(UObject* InTarget, FFrame& InStack)
{
	if (const auto FoundFunction = Function.Get();
		FoundFunction == nullptr || InStack.Code == nullptr || Method == nullptr)
	{
		const auto bHasReturnValue = FoundFunction != nullptr && FoundFunction->GetReturnProperty() != nullptr;

		SkipArguments(InStack,
		              FoundFunction != nullptr ? FoundFunction->NumParms - (bHasReturnValue ? 1 : 0) : 0,
		              bHasReturnValue);
	}
	else
	{
		void* Params = BufferAllocator.IsValid() ? BufferAllocator->Malloc() : nullptr;

		TArray<FOutParmRec> OutParmRecs;

		OutParmRecs.Reserve(PropertyDescriptors.Num());

		TArray<FProperty*> InitializedOutProperties;

		FOutParmRec* OutParams{};

		auto LastOutParam = &OutParams;

		void* ReturnAddress{};

		auto bArgumentsMatched = true;

		for (TFieldIterator<FProperty> Iterator(FoundFunction); Iterator && (Iterator->PropertyFlags & CPF_Parm);
		     ++Iterator)
		{
			const auto Property = *Iterator;

			const auto bHasArgument = *InStack.Code != EX_EndFunctionParms;

			bArgumentsMatched &= bHasArgument;

			InStack.MostRecentPropertyAddress = nullptr;

#if UE_F_FRAME_MOST_RECENT_PROPERTY_CONTAINER
			InStack.MostRecentPropertyContainer = nullptr;
#endif

			if (Property->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				if (bHasArgument)
				{
					InStack.StepCompiledIn<FProperty>(nullptr);

					ReturnAddress = InStack.MostRecentPropertyAddress;
				}

				continue;
			}

			const auto ParamAddress = Params != nullptr ? Property->ContainerPtrToValuePtr<void>(Params) : nullptr;

			const auto bIsOutParam = Property->HasAnyPropertyFlags(CPF_OutParm);

			if (!bIsOutParam && ParamAddress != nullptr)
			{
				Property->InitializeValue(ParamAddress);
			}

			if (bHasArgument)
			{
				if (bIsOutParam)
				{
					InStack.StepCompiledIn<FProperty>(nullptr);
				}
				else
				{
					InStack.StepCompiledIn<FProperty>(ParamAddress);
				}
			}

			if (bIsOutParam)
			{
				if (ParamAddress != nullptr && InStack.MostRecentPropertyAddress == nullptr)
				{
					Property->InitializeValue(ParamAddress);

					InitializedOutProperties.Add(Property);
				}

				auto& OutParmRec = OutParmRecs.AddDefaulted_GetRef();

				OutParmRec.Property = Property;

				OutParmRec.PropAddr = InStack.MostRecentPropertyAddress != nullptr
					                      ? InStack.MostRecentPropertyAddress
					                      : static_cast<uint8*>(ParamAddress);

				OutParmRec.NextOutParm = nullptr;

				*LastOutParam = &OutParmRec;

				LastOutParam = &OutParmRec.NextOutParm;
			}
		}

		if (*InStack.Code != EX_EndFunctionParms)
		{
			DestroyReturnValue(FoundFunction, ReturnAddress);

			while (InStack.Code != nullptr && *InStack.Code != EX_EndFunctionParms)
			{
				if (!SkipExpression(InStack))
				{
					InStack.Code = nullptr;

					break;
				}
			}
		}
		else if (!bArgumentsMatched)
		{
			DestroyReturnValue(FoundFunction, ReturnAddress);
		}
		else if (const auto ManagedHandle = FCSharpEnvironment::GetEnvironment().Bind(InTarget);
			IManagedHandleIsValid(ManagedHandle))
		{
			auto ReferenceParam = OutParams;

			auto OutParam = OutParams;

			Invoke(
				Method,
				ManagedHandle,
				[this, Params, &ReferenceParam](const int32 Index) -> void*
				{
					if (ReferencePropertyIndexes.Contains(Index))
					{
						if (const auto PropertyDescriptor = PropertyDescriptors[Index])
						{
							ReferenceParam = FindOutParmRec(ReferenceParam, PropertyDescriptor->GetProperty());

							if (ReferenceParam != nullptr)
							{
								return ReferenceParam->PropAddr;
							}
						}

						return nullptr;
					}

					if (PropertyDescriptors[Index] == nullptr)
					{
						return nullptr;
					}

					return Params != nullptr
						       ? PropertyDescriptors[Index]->ContainerPtrToValuePtr<void>(Params)
						       : nullptr;
				},
				ReturnAddress,
				[&OutParam](const FPropertyDescriptor* InPropertyDescriptor) -> void*
				{
					OutParam = FindOutParmRec(OutParam, InPropertyDescriptor->GetProperty());

					return OutParam != nullptr ? OutParam->PropAddr : nullptr;
				}
			);
		}
		else
		{
			DestroyReturnValue(FoundFunction, ReturnAddress);
		}

		if (Params != nullptr)
		{
			for (auto DestructorLink = FoundFunction->DestructorLink;
			     DestructorLink != nullptr;
			     DestructorLink = DestructorLink->DestructorLinkNext)
			{
				if (DestructorLink->HasAnyPropertyFlags(CPF_ReturnParm))
				{
					continue;
				}

				if (DestructorLink->HasAnyPropertyFlags(CPF_OutParm) &&
					!InitializedOutProperties.Contains(DestructorLink))
				{
					continue;
				}

				DestructorLink->DestroyValue_InContainer(Params);
			}

			BufferAllocator->Free(Params);
		}
	}
}

void FCSharpMixinDescriptor::CallCSharp(UObject* InTarget, void* InParams)
{
	if (Method != nullptr && Function.IsValid() && InParams != nullptr)
	{
		if (const auto ManagedHandle = FCSharpEnvironment::GetEnvironment().Bind(InTarget);
			IManagedHandleIsValid(ManagedHandle))
		{
			Invoke(
				Method,
				ManagedHandle,
				[this, InParams](const int32 Index) -> void*
				{
					return PropertyDescriptors[Index] != nullptr
						       ? PropertyDescriptors[Index]->ContainerPtrToValuePtr<void>(InParams)
						       : nullptr;
				},
				ReturnPropertyDescriptor != nullptr
					? ReturnPropertyDescriptor->ContainerPtrToValuePtr<void>(InParams)
					: nullptr,
				[InParams](const FPropertyDescriptor* InPropertyDescriptor) -> void*
				{
					return InPropertyDescriptor != nullptr
						       ? InPropertyDescriptor->ContainerPtrToValuePtr<void>(InParams)
						       : nullptr;
				}
			);
		}
	}
}

bool FCSharpMixinDescriptor::CallCSharp(UObject* InContext, FFrame& InStack, RESULT_DECL)
{
	if (const auto FoundFunction = Function.Get())
	{
		void* Params = InStack.Locals;

		FOutParmRec* NewOutParams{};

		TArray<FProperty*> InitializedParamProperties;

		if (InStack.Node != InStack.CurrentNativeFunction)
		{
			Params = BufferAllocator.IsValid() ? BufferAllocator->Malloc() : nullptr;

			if (Params != nullptr)
			{
				auto LastOutParam = &NewOutParams;

				for (auto Property = static_cast<FProperty*>(FoundFunction->ChildProperties);
				     *InStack.Code != EX_EndFunctionParms;
				     Property = static_cast<FProperty*>(Property->Next))
				{
					Property->InitializeValue_InContainer(Params);

					InitializedParamProperties.Add(Property);

					InStack.MostRecentPropertyAddress = nullptr;

					if (Property->HasAnyPropertyFlags(CPF_OutParm))
					{
						InStack.Step(InStack.Object, Property->ContainerPtrToValuePtr<uint8>(Params));

						if (LastOutParam != nullptr)
						{
							CA_SUPPRESS(6263)

							const auto OutParam = (FOutParmRec*)FMemory_Alloca(sizeof(FOutParmRec));

							OutParam->PropAddr = InStack.MostRecentPropertyAddress != nullptr
								                     ? InStack.MostRecentPropertyAddress
								                     : Property->ContainerPtrToValuePtr<uint8>(Params);

							OutParam->Property = Property;

							if (*LastOutParam != nullptr)
							{
								(*LastOutParam)->NextOutParm = OutParam;

								LastOutParam = &(*LastOutParam)->NextOutParm;
							}
							else
							{
								*LastOutParam = OutParam;
							}
						}
					}
					else
					{
						InStack.Step(InStack.Object, Property->ContainerPtrToValuePtr<uint8>(Params));
					}
				}
			}

			if (InStack.Code != nullptr)
			{
				InStack.SkipCode(1);
			}
		}

		auto OutParams = NewOutParams != nullptr ? NewOutParams : InStack.OutParms;

		auto ReferenceParam = OutParams;

		Invoke(
			Method,
			FCSharpEnvironment::GetEnvironment().Bind(InContext),
			[this, Params, &ReferenceParam](const int32 Index) -> void*
			{
				if (ReferencePropertyIndexes.Contains(Index))
				{
					if (const auto ReferencePropertyDescriptor = PropertyDescriptors[Index])
					{
						ReferenceParam = FindOutParmRec(ReferenceParam, ReferencePropertyDescriptor->GetProperty());

						if (ReferenceParam != nullptr)
						{
							return ReferenceParam->PropAddr;
						}
					}

					return nullptr;
				}

				return PropertyDescriptors[Index] != nullptr
					       ? PropertyDescriptors[Index]->ContainerPtrToValuePtr<void>(Params)
					       : nullptr;
			},
			RESULT_PARAM,
			[this, &OutParams](const FPropertyDescriptor* InPropertyDescriptor) -> void*
			{
				OutParams = InPropertyDescriptor != nullptr
					            ? FindOutParmRec(OutParams, InPropertyDescriptor->GetProperty())
					            : nullptr;

				return OutParams != nullptr ? OutParams->PropAddr : nullptr;
			}
		);

		if (Params != nullptr && Params != InStack.Locals)
		{
			for (auto DestructorLink = FoundFunction->DestructorLink;
			     DestructorLink != nullptr;
			     DestructorLink = DestructorLink->DestructorLinkNext)
			{
				if (InitializedParamProperties.Contains(DestructorLink))
				{
					DestructorLink->DestroyValue_InContainer(Params);
				}
			}

			BufferAllocator->Free(Params);
		}
	}

	return true;
}

uint32 FCSharpMixinDescriptor::GetFunctionHash() const
{
	return FunctionHash;
}

uint32 FCSharpMixinDescriptor::GetFunctionLayoutHash() const
{
	return FunctionLayoutHash;
}

void FCSharpMixinDescriptor::SkipArguments(FFrame& InStack, const int32 InParamCount, const bool bHasReturnValue)
{
	for (auto Index = 0; Index < InParamCount && InStack.Code != nullptr && *InStack.Code != EX_EndFunctionParms;
	     ++Index)
	{
		if (!SkipExpression(InStack))
		{
			InStack.Code = nullptr;

			return;
		}
	}

	if (bHasReturnValue && InStack.Code != nullptr && *InStack.Code != EX_EndFunctionParms)
	{
		SkipReturnArgument(InStack);
	}

	while (InStack.Code != nullptr && *InStack.Code != EX_EndFunctionParms)
	{
		if (!SkipExpression(InStack))
		{
			InStack.Code = nullptr;

			return;
		}
	}
}

bool FCSharpMixinDescriptor::SkipExpression(FFrame& InStack)
{
	InStack.MostRecentPropertyAddress = nullptr;

#if UE_F_FRAME_MOST_RECENT_PROPERTY_CONTAINER
	InStack.MostRecentPropertyContainer = nullptr;
#endif

	switch (*InStack.Code)
	{
	case EX_StructConst:
		{
			const auto Code = InStack.Code;

			++InStack.Code;

			const auto ScriptStruct = Cast<UScriptStruct>(InStack.ReadObject());

			const auto StructSize = InStack.ReadInt<int32>();

			InStack.Code = Code;

			TArray<uint8, TAlignedHeapAllocator<16>> Buffer;

			Buffer.AddZeroed(FMath::Max(StructSize, 1));

			if (ScriptStruct != nullptr)
			{
				ScriptStruct->InitializeStruct(Buffer.GetData());
			}

			InStack.Step(InStack.Object, Buffer.GetData());

			if (ScriptStruct != nullptr)
			{
				ScriptStruct->DestroyStruct(Buffer.GetData());
			}
		}
		break;

	case EX_StringConst:
	case EX_UnicodeStringConst:
		{
			FString Result;

			InStack.Step(InStack.Object, &Result);
		}
		break;

	case EX_TextConst:
		{
			FText Result;

			InStack.Step(InStack.Object, &Result);
		}
		break;

	case EX_SoftObjectConst:
		{
			FSoftObjectPtr Result;

			InStack.Step(InStack.Object, &Result);
		}
		break;

	case EX_FieldPathConst:
		{
			FFieldPath Result;

			InStack.Step(InStack.Object, &Result);
		}
		break;

	case EX_IntConst:
	case EX_Int64Const:
	case EX_UInt64Const:
	case EX_FloatConst:
	case EX_DoubleConst:
	case EX_ByteConst:
	case EX_IntConstByte:
	case EX_IntZero:
	case EX_IntOne:
	case EX_True:
	case EX_False:
	case EX_NameConst:
	case EX_ObjectConst:
	case EX_NoObject:
	case EX_NoInterface:
	case EX_Self:
	case EX_SkipOffsetConst:
	case EX_PropertyConst:
#if UE_E_EXPR_TOKEN_EX_BIT_FIELD_CONST
	case EX_BitFieldConst:
#endif
	case EX_InstanceDelegate:
	case EX_RotationConst:
	case EX_VectorConst:
	case EX_Vector3fConst:
	case EX_TransformConst:
		{
			alignas(16) uint8 Scratch[128] = {};

			InStack.Step(InStack.Object, Scratch);
		}
		break;

	default:
		return false;
	}

	return true;
}

FOutParmRec* FCSharpMixinDescriptor::FindOutParmRec(FOutParmRec* OutParam, const FProperty* OutProperty)
{
	FOutParmRec* FoundOutParm{};

	for (auto OutParm = OutParam; OutParm != nullptr; OutParm = OutParm->NextOutParm)
	{
		if (OutParm->Property == OutProperty)
		{
			FoundOutParm = OutParm;

			break;
		}
	}

	return FoundOutParm;
}

void FCSharpMixinDescriptor::DestroyReturnValue(const UFunction* InFunction, void* InReturnAddress)
{
	if (InFunction != nullptr && InReturnAddress != nullptr)
	{
		if (const auto ReturnProperty = InFunction->GetReturnProperty())
		{
			ReturnProperty->DestroyValue(InReturnAddress);

			FMemory::Memzero(InReturnAddress, ReturnProperty->GetSize());
		}
	}
}

void FCSharpMixinDescriptor::SkipReturnArgument(FFrame& InStack)
{
	if (InStack.Code != nullptr)
	{
		if (const auto OpCode = static_cast<EExprToken>(*InStack.Code);
			OpCode != EX_LocalVariable && OpCode != EX_InstanceVariable && OpCode != EX_DefaultVariable)
		{
			if (!SkipExpression(InStack))
			{
				InStack.Code = nullptr;
			}
		}
		else
		{
			const auto SavedCode = InStack.Code;

			++InStack.Code;

			const auto Property = InStack.ReadPropertyUnchecked();

			InStack.Code = SavedCode;

			InStack.MostRecentPropertyAddress = nullptr;

			InStack.Step(InStack.Object, nullptr);

			if (Property != nullptr && InStack.MostRecentPropertyAddress != nullptr)
			{
				Property->DestroyValue(InStack.MostRecentPropertyAddress);

				FMemory::Memzero(InStack.MostRecentPropertyAddress, Property->GetSize());
			}
		}
	}
}
