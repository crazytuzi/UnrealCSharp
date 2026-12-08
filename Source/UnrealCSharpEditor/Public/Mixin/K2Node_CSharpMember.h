#pragma once

#include "CoreMinimal.h"
#include "K2Node.h"
#include "Mixin/FCSharpMixinMemberLibrary.h"
#include "Mixin/FCSharpMixinMemberNodeInfo.h"
#include "Mixin/CSharpMixinPinInfo.h"
#include "K2Node_CSharpMember.generated.h"

class FBlueprintActionDatabaseRegistrar;
struct FBPTerminal;
struct FKismetFunctionContext;

UCLASS(Abstract)
class UK2Node_CSharpMember : public UK2Node
{
	GENERATED_BODY()

public:
	virtual void GetPinHoverText(const UEdGraphPin& Pin, FString& HoverTextOut) const override;

	virtual void AllocateDefaultPins() override;

	virtual FLinearColor GetNodeTitleColor() const override;

	virtual FText GetTooltipText() const override;

	virtual FText GetKeywords() const override;

	virtual bool HasExternalDependencies(TArray<UStruct*>* OptionalOutput) const override;

	virtual void ValidateNodeDuringCompilation(FCompilerResultsLog& MessageLog) const override;

	virtual bool IsNodePure() const override;

	virtual bool IsActionFilteredOut(FBlueprintActionFilter const& Filter) override;

	virtual void ExpandNode(FKismetCompilerContext& CompilerContext, UEdGraph* SourceGraph) override;

	virtual FNodeHandlingFunctor* CreateNodeHandler(FKismetCompilerContext& CompilerContext) const override;

	virtual void GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const override;

	virtual FText GetMenuCategory() const override;

public:
	virtual ECSharpMixinMemberType GetMemberType() const;

	virtual bool IsMemberTypeSupported(ECSharpMixinMemberType InMemberType) const;

	virtual void SetNodeInfo(const FCSharpMixinMemberNodeInfo& InNodeInfo);

	virtual FText GetMenuName(const FCSharpMixinMemberNodeInfo& InNodeInfo) const;

	UFunction* GetFunction() const;

	UEdGraphPin* GetTargetPin() const;

	void GetParameterPins(TArray<UEdGraphPin*>& OutPins) const;

	bool RefreshNodeInfo();

	TUniquePtr<FCSharpMixinMember> FindMember() const;

	uint32 GetFunctionLayoutHash() const;

	static bool MakeSignature(const FCSharpMixinMember& InMember, TArray<FCSharpMixinPinInfo>& OutPinInfos,
	                          uint32& OutFunctionHash, bool& OutIsPure);

	static FCSharpMixinMemberNodeInfo MakeNodeInfo(const FCSharpMixinMember& InMember);

	static FBPTerminal* MakeBPTerminal(FKismetFunctionContext& InContext, UEdGraphPin* InTargetPin);

protected:
	virtual void ValidateSignature(FCompilerResultsLog& MessageLog) const;

	FText GetOwnerClassDisplayName() const;

	bool IsTargetSelf() const;

	UEdGraphPin* CreateTargetPin();

private:
	static void OnCustomize(UEdGraphNode* InNode, bool bIsTemplateNode, FCSharpMixinMemberNodeInfo InNodeInfo);

public:
	UPROPERTY()
	TObjectPtr<UClass> OwnerClass;

	UPROPERTY()
	FName MemberName;

	UPROPERTY()
	int32 ParamCount{};

	UPROPERTY()
	bool bIsPure{};

	UPROPERTY()
	int32 FunctionHash{};

	UPROPERTY()
	FString DisplayName;

	UPROPERTY()
	FString Category;

	UPROPERTY()
	FString ToolTip;

	UPROPERTY()
	TArray<FCSharpMixinPinInfo> PinInfos;
};
