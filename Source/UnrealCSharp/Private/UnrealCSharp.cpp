// Copyright Epic Games, Inc. All Rights Reserved.

#include "UnrealCSharp.h"
#include "Delegate/FUnrealCSharpCoreModuleDelegates.h"
#include "Delegate/FUnrealCSharpModuleDelegates.h"
#include "Dynamic/FDynamicGenerator.h"
#include "Misc/CoreDelegates.h"
#include "UnrealCSharpCore.h"
#include "UEVersion.h"

#define LOCTEXT_NAMESPACE "FUnrealCSharpModule"

void FUnrealCSharpModule::StartupModule()
{
	OnUnrealCSharpCoreModuleActiveDelegateHandle = FUnrealCSharpCoreModuleDelegates::OnUnrealCSharpCoreModuleActive.
		AddRaw(this, &FUnrealCSharpModule::OnUnrealCSharpCoreModuleActive);

	OnUnrealCSharpCoreModuleInActiveDelegateHandle = FUnrealCSharpCoreModuleDelegates::OnUnrealCSharpCoreModuleInActive.
		AddRaw(this, &FUnrealCSharpModule::OnUnrealCSharpCoreModuleInActive);

#if !WITH_EDITOR
#if UE_F_CORE_DELEGATES_GET_ON_POST_ENGINE_INIT
	OnPostEngineInitDelegateHandle = FCoreDelegates::GetOnPostEngineInit().AddRaw(
		this, &FUnrealCSharpModule::OnPostEngineInit);
#else
	OnPostEngineInitDelegateHandle = FCoreDelegates::OnPostEngineInit.AddRaw(
		this, &FUnrealCSharpModule::OnPostEngineInit);
#endif
#endif
}

void FUnrealCSharpModule::ShutdownModule()
{
	if (OnPostEngineInitDelegateHandle.IsValid())
	{
#if UE_F_CORE_DELEGATES_GET_ON_POST_ENGINE_INIT
		FCoreDelegates::GetOnPostEngineInit().Remove(OnPostEngineInitDelegateHandle);
#else
		FCoreDelegates::OnPostEngineInit.Remove(OnPostEngineInitDelegateHandle);
#endif

		OnPostEngineInitDelegateHandle.Reset();
	}

	if (OnUnrealCSharpCoreModuleInActiveDelegateHandle.IsValid())
	{
		FUnrealCSharpCoreModuleDelegates::OnUnrealCSharpCoreModuleInActive.Remove(
			OnUnrealCSharpCoreModuleInActiveDelegateHandle);
	}

	if (OnUnrealCSharpCoreModuleActiveDelegateHandle.IsValid())
	{
		FUnrealCSharpCoreModuleDelegates::OnUnrealCSharpCoreModuleActive.Remove(
			OnUnrealCSharpCoreModuleActiveDelegateHandle);
	}

	FUnrealCSharpModuleDelegates::GetOnModuleShutdown().Broadcast();
}

void FUnrealCSharpModule::OnUnrealCSharpCoreModuleActive()
{
#if WITH_EDITOR
	if (IsRunningGame() || FDynamicGenerator::IsOutdated())
	{
		FDynamicGenerator::Generator();
	}
#else
	if (!OnPostEngineInitDelegateHandle.IsValid())
	{
		FDynamicGenerator::Generator();
	}
#endif

	FUnrealCSharpModuleDelegates::GetOnUnrealCSharpModuleActive().Broadcast();
}

void FUnrealCSharpModule::OnUnrealCSharpCoreModuleInActive()
{
	FUnrealCSharpModuleDelegates::GetOnUnrealCSharpModuleInActive().Broadcast();
}

void FUnrealCSharpModule::OnPostEngineInit()
{
#if UE_F_CORE_DELEGATES_GET_ON_POST_ENGINE_INIT
	FCoreDelegates::GetOnPostEngineInit().Remove(OnPostEngineInitDelegateHandle);
#else
	FCoreDelegates::OnPostEngineInit.Remove(OnPostEngineInitDelegateHandle);
#endif

	OnPostEngineInitDelegateHandle.Reset();

	if (FUnrealCSharpCoreModule::Get().IsActive())
	{
		FDynamicGenerator::Generator();
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FUnrealCSharpModule, UnrealCSharp)
