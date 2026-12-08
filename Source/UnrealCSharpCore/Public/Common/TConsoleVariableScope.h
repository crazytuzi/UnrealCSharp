#pragma once

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include <type_traits>

template <typename T>
class TConsoleVariableScope
{
public:
	explicit TConsoleVariableScope(const TCHAR* InName, const T& InValue) :
		ConsoleVariable(IConsoleManager::Get().FindConsoleVariable(InName))
	{
		if (ConsoleVariable != nullptr)
		{
			PreviousValue = GetValue(ConsoleVariable);

			SetValue(ConsoleVariable, InValue);
		}
	}

	~TConsoleVariableScope()
	{
		if (ConsoleVariable != nullptr)
		{
			SetValue(ConsoleVariable, PreviousValue);
		}
	}

	TConsoleVariableScope(const TConsoleVariableScope&) = delete;

	TConsoleVariableScope& operator=(const TConsoleVariableScope&) = delete;

private:
	static T GetValue(const IConsoleVariable* InConsoleVariable)
	{
		if constexpr (std::is_same_v<T, bool>)
		{
			return InConsoleVariable->GetInt() != 0;
		}
		else if constexpr (std::is_same_v<T, int32>)
		{
			return InConsoleVariable->GetInt();
		}
		else if constexpr (std::is_same_v<T, float>)
		{
			return InConsoleVariable->GetFloat();
		}
		else if constexpr (std::is_same_v<T, FString>)
		{
			return InConsoleVariable->GetString();
		}
		else
		{
			return T{};
		}
	}

	static void SetValue(IConsoleVariable* InConsoleVariable, const T& InValue)
	{
		if constexpr (std::is_same_v<T, bool>)
		{
			InConsoleVariable->Set(InValue ? 1 : 0, ECVF_SetByCode);
		}
		else if constexpr (std::is_same_v<T, int32>)
		{
			InConsoleVariable->Set(InValue, ECVF_SetByCode);
		}
		else if constexpr (std::is_same_v<T, float>)
		{
			InConsoleVariable->Set(InValue, ECVF_SetByCode);
		}
		else if constexpr (std::is_same_v<T, FString>)
		{
			InConsoleVariable->Set(*InValue, ECVF_SetByCode);
		}
	}

	IConsoleVariable* ConsoleVariable{};

	T PreviousValue{};
};
