#include "Widgets/Menu/Pause/MenuPause.h"
#include "Character/Controller/Player/Player_Controller.h"
#include "Widgets/Menu/Options/MenuOptions.h"
#include "Components/WidgetSwitcher.h"
#include "Kismet/GameplayStatics.h"
#include "Components/Button.h"

void UMenuPause::NativeConstruct()
{
	Super::NativeConstruct();

	BTN_Continuar->OnClicked.AddDynamic(this, &UMenuPause::OnClicked_BTN_Continuar);
	BTN_Opcoes->OnClicked.AddDynamic(this, &UMenuPause::OnClicked_BTN_Opcoes);
	BTN_Mundos->OnClicked.AddDynamic(this, &UMenuPause::OnClicked_BTN_Mundos);
	BTN_Sair->OnClicked.AddDynamic(this, &UMenuPause::OnClicked_BTN_Sair);

	WS_Menu->SetActiveWidgetIndex(0);
}

void UMenuPause::OnClicked_BTN_Continuar()
{
	if (APlayer_Controller* const Pc = Cast<APlayer_Controller>(GetOwningPlayer()))
	{
		Pc->AddOrRemoveMenuPause(false);
	}
}

void UMenuPause::OnClicked_BTN_Opcoes()
{
	if (IsValid(LastWidget) && LastWidget->GetIsEnabled()) LastWidget->SetIsEnabled(false);

	LastWidget = WS_Menu->GetActiveWidget();

	WS_Menu->SetActiveWidgetIndex(1);
	WS_Menu->GetActiveWidget()->SetIsEnabled(true);

	if (UMenuOptions* const Options = Cast<UMenuOptions>(WS_Menu->GetActiveWidget())) Options->Init();

	LastWidget->SetIsEnabled(false);
}

void UMenuPause::OnClicked_BTN_Mundos()
{
	if (Map_MapaSelection.IsNone()) return;

	if (APlayer_Controller* const Pc = Cast<APlayer_Controller>(GetOwningPlayer()))
	{
		Pc->AddOrRemoveMenuPause(false);
	}

	UGameplayStatics::OpenLevel(GetWorld(), Map_MapaSelection);
}

void UMenuPause::OnClicked_BTN_Sair()
{
	if (Map_MainMenu.IsNone()) return;

	UGameplayStatics::OpenLevel(GetWorld(), Map_MainMenu);
}

void UMenuPause::NativeDestruct()
{
	Super::NativeDestruct();

	BTN_Continuar->OnClicked.RemoveDynamic(this, &UMenuPause::OnClicked_BTN_Continuar);
	BTN_Opcoes->OnClicked.RemoveDynamic(this, &UMenuPause::OnClicked_BTN_Opcoes);
	BTN_Mundos->OnClicked.RemoveDynamic(this, &UMenuPause::OnClicked_BTN_Mundos);
	BTN_Sair->OnClicked.RemoveDynamic(this, &UMenuPause::OnClicked_BTN_Sair);
}
