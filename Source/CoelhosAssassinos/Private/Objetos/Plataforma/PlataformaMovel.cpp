#include "Objetos/Plataforma/PlataformaMovel.h"
#include "Components/SplineComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h" 
#include "PaperFlipbookComponent.h"
#include "Kismet\GameplayStatics.h"
#include "TimerManager.h"

APlataformaMovel::APlataformaMovel()
{
	PrimaryActorTick.bCanEverTick = false;

	CurrentDistance = 0.f;
	MovementSpeed = 5.f;
	Direction = 1;
	bCanMove = true;

	Comp_Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline Component"));
	SetRootComponent(Comp_Spline);

	Comp_BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("Box Collision"));
	Comp_BoxCollision->SetupAttachment(RootComponent);

	Comp_PaperFlipbook = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("Paper Sprite Component"));
	Comp_PaperFlipbook->SetupAttachment(Comp_BoxCollision);

	Comp_Audio = CreateDefaultSubobject<UAudioComponent>(TEXT("Componente Audio"));
	Comp_Audio->SetupAttachment(RootComponent);
	Comp_Audio->bAutoActivate = false;
	Comp_Audio->bOverrideAttenuation = true;
}

void APlataformaMovel::BeginPlay()
{
	Super::BeginPlay();

	if (!Comp_Spline) return;

	SplineLenght = Comp_Spline->GetSplineLength();

	if (SB_Base)
	{
		Comp_Audio->SetSound(SB_Base);
		Comp_Audio->Play();
	}

	LastTime = GetWorld()->GetTimeSeconds();

	GetWorldTimerManager().SetTimer(TH_Movement, this, &APlataformaMovel::Move, 1.f / 60.f, true);
}

void APlataformaMovel::Move()
{
	if (!Comp_Spline || !bCanMove) return;

	const double Now = GetWorld()->GetTimeSeconds();
	const float DeltaTime = Now - LastTime;
	LastTime = Now;

	CurrentDistance += (MovementSpeed * DeltaTime) * Direction;

	if (CurrentDistance >= SplineLenght || CurrentDistance <= 0.f)
	{
		CurrentDistance = FMath::Clamp(CurrentDistance, 0.f, SplineLenght);
		Direction *= -1;
		bCanMove = false;

		GetWorldTimerManager().PauseTimer(TH_Movement);
		GetWorldTimerManager().SetTimer(TH_Esperar, this, &APlataformaMovel::Esperar, 1.f);
	}

	Comp_BoxCollision->SetWorldLocation(Comp_Spline->GetLocationAtDistanceAlongSpline(CurrentDistance, ESplineCoordinateSpace::World));
}

void APlataformaMovel::Esperar()
{
	bCanMove = true;

	LastTime = GetWorld()->GetTimeSeconds();

	GetWorldTimerManager().UnPauseTimer(TH_Movement);
}
