#pragma once

#if WITH_EDITOR
#include "IDirectoryWatcher.h"
#include "EDynamicType.h"
#include "Reflection/FClassReflection.h"
#endif

class UNREALCSHARPCORE_API FDynamicGenerator
{
public:
	static void Generator();

	static void Reset();

	static bool IsDynamicClass(const UClass* InClass);

	static bool IsDynamicStruct(const UScriptStruct* InScriptStruct);

	static bool IsDynamicEnum(const UEnum* InEnum);

	static FString GetNameSpace(const UClass* InClass);

	static FString GetNameSpace(const UScriptStruct* InScriptStruct);

	static FString GetNameSpace(const UEnum* InEnum);

#if WITH_EDITOR
	static void CodeAnalysisGenerator();

	static void SetCodeAnalysisDynamicFilesMap();

	static FString GetDynamicFile(const UClass* InClass);

	static FString GetDynamicFile(const FString& InName);

	static FString GetDynamicNormalizeFile(const UClass* InClass);

	static void Generator(const TArray<FFileChangeData>& InFileChangeData);

	static bool HasDynamicFileChanged(const TArray<FFileChangeData>& InFileChangeData);

	static void OnPrePIEEnded(const bool bIsSimulating);

	static bool IsFullGenerator();

	static bool IsOutdated();

	static void MarkOutdated();

	static EDynamicType GetDynamicType(const FString& InFile, FClassReflection*& OutClass);

private:
	static FString FindDynamicName(const FString& InFile);

	static bool IsDynamicFile(const FString& InFile);

	static TSharedPtr<const TMap<FString, FString>, ESPMode::ThreadSafe> GetCodeAnalysisDynamicFilesMap();

	static bool bIsFullGenerator;

	static bool bIsOutdated;

	static FCriticalSection CriticalSection;

	static TSharedPtr<const TMap<FString, FString>, ESPMode::ThreadSafe> CodeAnalysisDynamicFilesMap;
#endif
};
