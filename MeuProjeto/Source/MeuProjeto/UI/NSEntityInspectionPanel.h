#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NSEntityInspectionPanel.generated.h"

class ANSBoardUnit;
class ANSBoardField;
class UBorder;
class UTextBlock;

UCLASS()
class MEUPROJETO_API UNSEntityInspectionPanel : public UUserWidget
{
    GENERATED_BODY()
public:
    void ShowUnit(const ANSBoardUnit* Unit);
    void ShowField(const ANSBoardField* Field);
    void ClearEntity();
    bool HasEntity() const { return InspectedInstanceId.IsValid(); }
    const FGuid& GetInspectedInstanceId() const { return InspectedInstanceId; }
protected:
    virtual void NativeOnInitialized() override;
private:
    UPROPERTY(Transient) TObjectPtr<UBorder> Background;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Title;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Stats;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Details;
    FGuid InspectedInstanceId;
};
