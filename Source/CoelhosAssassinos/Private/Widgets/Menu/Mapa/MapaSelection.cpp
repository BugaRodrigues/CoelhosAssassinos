#include "Widgets/Menu/Mapa/MapaSelection.h"
#include "Widgets/Menu/Mapa/Button_MapaSelection.h"
#include "Interface/SaveGame/Interface_SaveGame.h"
#include "Components/ScrollBoxSlot.h"
#include "Kismet/GameplayStatics.h"
#include "Components/ScrollBox.h"
#include "Components/Button.h"

void UMapaSelection::NativeConstruct()
{
	Super::NativeConstruct();

	Btn_Voltar->OnClicked.AddDynamic(this, &UMapaSelection::OnClicked_BtnVoltar);

	if (!Class_Btn_Mapa) return;

	SetLevelsButtons();
}

void UMapaSelection::SetLevelsButtons()
{
	UGame_Save* GameData = GetGameData();
	if (!GameData) return;

	FName MapaReferencia = (GameData->Mapa_Atual.IsNone()) ? GameData->Mapa_Inicial : GameData->Mapa_Atual;

	UButton_MapaSelection* Btn_Mapa;

	double PosX = 100.;
	int32 Index = 1, Inversor = 1;

	for (const FName Mapa : Mapas)
	{
		Btn_Mapa = CreateWidget<UButton_MapaSelection>(this, Class_Btn_Mapa);
		if (!Btn_Mapa) return;

		Btn_Mapa->Mapa = Mapa;
		Btn_Mapa->TextIndice = FText::FromString(FString::FromInt(Index++));

		if (GameData->Mapas_Completos.Contains(Mapa))
		{
			Btn_Mapa->StateLevel = ELevelState::Completo;
		}
		else if (Mapa.IsEqual(MapaReferencia))
		{
			Btn_Mapa->StateLevel = ELevelState::Atual;
		}
		else
		{
			Btn_Mapa->StateLevel = ELevelState::Bloqueado;
		}

		Sc_MainPanel->AddChild(Btn_Mapa);
	}

	SetLayoutButtons(Sc_MainPanel->GetAllChildren());
}

void UMapaSelection::SetLayoutButtons(const TArray<UWidget*>& Childs)
{
	UScrollBoxSlot* Sc_Slot;

	for (int32 i = 0; i < Childs.Num(); i++)
	{
		Sc_Slot = Cast<UScrollBoxSlot>(Childs[i]->Slot);
		if (!Sc_Slot) return;

		Sc_Slot->SetHorizontalAlignment(HAlign_Center);

		if (!i)
		{
			Sc_Slot->SetPadding(FMargin(50.f, 0.f, 50.f, 400.f));
			Sc_Slot->SetVerticalAlignment(VAlign_Top);
		}
		else 
		{
			Sc_Slot->SetPadding(FMargin(50.f, 0.f, 50.f, 100.f));
			Sc_Slot->SetVerticalAlignment((i % 2 == 0) ? VAlign_Top : VAlign_Bottom);
		}
	}
}

void UMapaSelection::OnClicked_BtnVoltar()
{
	if (Map_MainMenu.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("Map Menu Principal nao definido!"));
	}
	else
	{
		UGameplayStatics::OpenLevel(this, Map_MainMenu);
	}
}

void UMapaSelection::NativeDestruct()
{
	Super::NativeDestruct();

	Btn_Voltar->OnClicked.RemoveAll(this);
}

UGame_Save* UMapaSelection::GetGameData()
{
	UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(this);
	if (!GameInstance) return nullptr;

	IInterface_SaveGame* Interface = Cast<IInterface_SaveGame>(GameInstance);
	if (!Interface) return nullptr;

	return Interface->GetGameData();
}
