#include "Dynamic/FDynamicGenerator.h"
#include "Misc/ScopeExit.h"
#include "CoreMacro/Macro.h"
#include "Domain/Script/FScriptDomainScope.h"
#include "Dynamic/FDynamicEnumGenerator.h"
#include "Dynamic/FDynamicStructGenerator.h"
#include "Dynamic/FDynamicInterfaceGenerator.h"
#include "Dynamic/FDynamicClassGenerator.h"
#include "Dynamic/FDynamicGeneratorCore.h"
#include "Common/FUnrealCSharpFunctionLibrary.h"
#include "Reflection/FReflectionRegistry.h"
#include "Delegate/FUnrealCSharpCoreModuleDelegates.h"

#if WITH_EDITOR
bool FDynamicGenerator::bIsFullGenerator{};

bool FDynamicGenerator::bIsOutdated{};

FCriticalSection FDynamicGenerator::CriticalSection{};

TSharedPtr<const TMap<FString, FString>, ESPMode::ThreadSafe> FDynamicGenerator::CodeAnalysisDynamicFilesMap{};
#endif

void FDynamicGenerator::Generator()
{
#if WITH_EDITOR
	bIsFullGenerator = true;
#endif

	bool bSucceeded{};

	ON_SCOPE_EXIT
	{
		FDynamicGeneratorCore::Reset();

#if WITH_EDITOR
		bIsFullGenerator = false;

		if (bSucceeded)
		{
			bIsOutdated = false;
		}
#endif
	};

	FScriptDomainScope([&bSucceeded]()
	{
		FDynamicEnumGenerator::Generator();

		FDynamicStructGenerator::Generator();

		FDynamicInterfaceGenerator::Generator();

		FDynamicClassGenerator::Generator();

		FDynamicGeneratorCore::Generator();

		bSucceeded = true;
	});

	if (bSucceeded)
	{
		FUnrealCSharpCoreModuleDelegates::OnEndDynamicGenerator.Broadcast();
	}
}

void FDynamicGenerator::Reset()
{
	FDynamicClassGenerator::Reset();

	FDynamicInterfaceGenerator::Reset();

	FDynamicStructGenerator::Reset();

	FDynamicEnumGenerator::Reset();
}

bool FDynamicGenerator::IsDynamicClass(const UClass* InClass)
{
	return InClass->IsChildOf(UInterface::StaticClass())
		       ? FDynamicInterfaceGenerator::IsDynamicInterface(InClass)
		       : FDynamicClassGenerator::IsDynamicClass(InClass);
}

bool FDynamicGenerator::IsDynamicStruct(const UScriptStruct* InScriptStruct)
{
	return FDynamicStructGenerator::IsDynamicStruct(InScriptStruct);
}

bool FDynamicGenerator::IsDynamicEnum(const UEnum* InEnum)
{
	return FDynamicEnumGenerator::IsDynamicEnum(InEnum);
}

FString FDynamicGenerator::GetNameSpace(const UClass* InClass)
{
	return InClass->IsChildOf(UInterface::StaticClass())
		       ? FDynamicInterfaceGenerator::GetNameSpace(InClass)
		       : FDynamicClassGenerator::GetNameSpace(InClass);
}

FString FDynamicGenerator::GetNameSpace(const UScriptStruct* InScriptStruct)
{
	return FDynamicStructGenerator::GetNameSpace(InScriptStruct);
}

FString FDynamicGenerator::GetNameSpace(const UEnum* InEnum)
{
	return FDynamicEnumGenerator::GetNameSpace(InEnum);
}

#if WITH_EDITOR
void FDynamicGenerator::CodeAnalysisGenerator()
{
	FDynamicGeneratorCore::BeginCodeAnalysisGenerator();

	FDynamicEnumGenerator::CodeAnalysisGenerator();

	FDynamicStructGenerator::CodeAnalysisGenerator();

	FDynamicInterfaceGenerator::CodeAnalysisGenerator();

	FDynamicClassGenerator::CodeAnalysisGenerator();

	FDynamicGeneratorCore::EndCodeAnalysisGenerator();

	if (IsRunningCookCommandlet())
	{
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true);
	}
}

void FDynamicGenerator::SetCodeAnalysisDynamicFilesMap()
{
	FScopeLock ScopeLock(&CriticalSection);

	CodeAnalysisDynamicFilesMap = MakeShared<TMap<FString, FString>, ESPMode::ThreadSafe>(
		FUnrealCSharpFunctionLibrary::LoadFileToString(FString::Printf(TEXT(
			"%s/%s.json"
		),
		                                                               *FUnrealCSharpFunctionLibrary::GetCodeAnalysisPath(),
		                                                               *DYNAMIC_FILE
		)));
}

FString FDynamicGenerator::GetDynamicFile(const UClass* InClass)
{
	return GetDynamicFile(FString::Printf(TEXT(
		"%s.%s"),
	                                      *GetNameSpace(InClass),
	                                      *FUnrealCSharpFunctionLibrary::GetFullClass(InClass)
	));
}

FString FDynamicGenerator::GetDynamicFile(const FString& InName)
{
	if (const auto FoundCodeAnalysisDynamicFilesMap = GetCodeAnalysisDynamicFilesMap())
	{
		if (const auto FoundDynamicFile = FoundCodeAnalysisDynamicFilesMap->Find(InName))
		{
			return *FoundDynamicFile;
		}
	}

	return {};
}

FString FDynamicGenerator::GetDynamicNormalizeFile(const UClass* InClass)
{
	auto File = GetDynamicFile(InClass);

	FPaths::NormalizeFilename(File);

	return File;
}

void FDynamicGenerator::Generator(const TArray<FFileChangeData>& InFileChangeData)
{
	TArray<FString> ChangedFiles;

	ChangedFiles.Reserve(InFileChangeData.Num());

	for (const auto& Data : InFileChangeData)
	{
		if (IsDynamicFile(Data.Filename) && IFileManager::Get().FileExists(*Data.Filename))
		{
			ChangedFiles.AddUnique(Data.Filename);
		}
	}

	if (!ChangedFiles.IsEmpty())
	{
		FDynamicGeneratorCore::BeginCodeAnalysisGenerator();

		bool bSucceeded{};

		FScriptDomainScope([&ChangedFiles, &bSucceeded]()
		{
			for (const auto& File : ChangedFiles)
			{
				switch (FClassReflection* Class; GetDynamicType(File, Class))
				{
				case EDynamicType::Class:
					{
						FDynamicClassGenerator::Generator(Class, EDynamicClassGeneratorType::FileChange);
					}
					break;
				case EDynamicType::Struct:
					{
						FDynamicStructGenerator::Generator(Class);
					}
					break;
				case EDynamicType::Enum:
					{
						FDynamicEnumGenerator::Generator(Class);
					}
					break;
				case EDynamicType::Interface:
					{
						FDynamicInterfaceGenerator::Generator(Class);
					}
					break;
				default: ;
				}
			}

			bSucceeded = true;
		});

#if WITH_EDITOR
		if (bSucceeded)
		{
			bIsOutdated = false;
		}
#endif

		FDynamicGeneratorCore::EndCodeAnalysisGenerator();
	}
}

bool FDynamicGenerator::HasDynamicFileChanged(const TArray<FFileChangeData>& InFileChangeData)
{
	for (const auto& Data : InFileChangeData)
	{
		if (IsDynamicFile(Data.Filename))
		{
			return true;
		}
	}

	return false;
}

void FDynamicGenerator::OnPrePIEEnded(const bool bIsSimulating)
{
	FDynamicClassGenerator::OnPrePIEEnded(bIsSimulating);
}

bool FDynamicGenerator::IsFullGenerator()
{
	return bIsFullGenerator;
}

bool FDynamicGenerator::IsOutdated()
{
	return bIsOutdated;
}

void FDynamicGenerator::MarkOutdated()
{
	bIsOutdated = true;
}

EDynamicType FDynamicGenerator::GetDynamicType(const FString& InFile, FClassReflection*& OutClass)
{
	if (const auto Name = FindDynamicName(InFile);
		!Name.IsEmpty())
	{
		if (auto Index = 0; Name.FindLastChar(TEXT('.'), Index))
		{
			OutClass = FReflectionRegistry::Get().GetClass(
				Name.Left(Index), Name.Right(Name.Len() - Index - 1));

			return FDynamicGeneratorCore::GetDynamicType(Name);
		}
	}

	return EDynamicType::None;
}

FString FDynamicGenerator::FindDynamicName(const FString& InFile)
{
	if (const auto FoundCodeAnalysisDynamicFilesMap = GetCodeAnalysisDynamicFilesMap())
	{
		for (const auto& [Name, File] : *FoundCodeAnalysisDynamicFilesMap)
		{
			if (FPaths::IsSamePath(File, InFile))
			{
				return Name;
			}
		}
	}

	return {};
}

bool FDynamicGenerator::IsDynamicFile(const FString& InFile)
{
	return !FindDynamicName(InFile).IsEmpty();
}

TSharedPtr<const TMap<FString, FString>, ESPMode::ThreadSafe> FDynamicGenerator::GetCodeAnalysisDynamicFilesMap()
{
	FScopeLock ScopeLock(&CriticalSection);

	return CodeAnalysisDynamicFilesMap;
}
#endif
