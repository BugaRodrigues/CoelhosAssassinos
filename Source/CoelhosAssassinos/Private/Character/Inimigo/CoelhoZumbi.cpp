#include "Character/Inimigo/CoelhoZumbi.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/CapsuleComponent.h"
#include "Character/Player/Cpp_Player.h"
#include "Components/AudioComponent.h"
#include "PaperZDAnimationComponent.h"
#include "Components/BoxComponent.h" 
#include "Kismet/GameplayStatics.h"
#include "PaperFlipbookComponent.h"
#include "TimerManager.h"

ACoelhoZumbi::ACoelhoZumbi()
{
	PrimaryActorTick.bCanEverTick = true;

	Vida = 2;
	Velocidade = 300.;
	bCanMove = true;
	StompTolerance = 10.f;

	SetRootComponent(GetCapsuleComponent());
	GetCapsuleComponent()->OnComponentBeginOverlap.AddDynamic(this, &ACoelhoZumbi::OnInimigoBeginOverlap);

	Comp_Box_Chao = CreateDefaultSubobject<UBoxComponent>(TEXT("Box Collision Chao"));
	Comp_Box_Chao->SetupAttachment(GetRootComponent());
	Comp_Box_Chao->OnComponentEndOverlap.AddDynamic(this, &ACoelhoZumbi::OnEndCollisionChao);

	Comp_Box_Parede = CreateDefaultSubobject<UBoxComponent>(TEXT("Box Collision Parede"));
	Comp_Box_Parede->SetupAttachment(GetRootComponent());
	Comp_Box_Parede->OnComponentBeginOverlap.AddDynamic(this, &ACoelhoZumbi::OnBeginCollisionParede);

	Comp_Animation = CreateDefaultSubobject<UPaperZDAnimationComponent>(TEXT("PaperZD Animation"));

	Comp_Audio = CreateDefaultSubobject<UAudioComponent>(TEXT("Componente Audio"));
	Comp_Audio->SetupAttachment(RootComponent);

	GetCharacterMovement()->SetPlaneConstraintEnabled(true);
	GetCharacterMovement()->SetPlaneConstraintAxisSetting(EPlaneConstraintAxisSetting::X);
	GetCharacterMovement()->SetPlaneConstraintOrigin(FVector(-1.f, 0.f, 0.f));
	GetCharacterMovement()->bSnapToPlaneAtStart = true;

	Tags.Add(FName("Inimigo"));
}

void ACoelhoZumbi::BeginPlay()
{
	Super::BeginPlay();

	Direction = GetRootComponent()->GetRelativeRotation().Yaw > 0 ? 1 : -1;

	Mat_Inst_Dynamic = CreateMaterial();
}

void ACoelhoZumbi::Tick(float DeltaTime)
{
	if (bCanMove)
	{
		AddMovementInput(FVector(0., Direction, 0.), Velocidade);
	}
}

void ACoelhoZumbi::OnEndCollisionChao(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (OtherActor && OtherActor != this)
	{
		if (!OtherActor->ActorHasTag("Mapa")) return;

		Direction *= -1;

		GetRootComponent()->SetRelativeRotation(FRotator(0.f, Direction < 0 ? -90.f : 90.f, 0.f));
	}
}

void ACoelhoZumbi::OnBeginCollisionParede(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor)
	{
		if (OtherActor->ActorHasTag("Player")) return;

		Direction *= -1;

		GetRootComponent()->SetRelativeRotation(FRotator(0.f, Direction < 0 ? -90.f : 90.f, 0.f));
	}
}

void ACoelhoZumbi::OnInimigoBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor != this)
	{
		if (ACpp_Player* const Player = Cast<ACpp_Player>(OtherActor))
		{
			const float PlayerFeet = Player->GetActorLocation().Z - Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			const float EnemyHead = GetActorLocation().Z + GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - StompTolerance;

			if (PlayerFeet <= EnemyHead)
			{
				UGameplayStatics::ApplyDamage(OtherActor, 1.f, GetController(), this, UDamageType::StaticClass());

				bCanMove = false;

				GetWorldTimerManager().SetTimer(TH_Parou, [this] () { bCanMove = true; }, .75f, false);
			}
			else
			{
				Player->LandOnEnemy(this);
			}
		}
	}
}

float ACoelhoZumbi::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	PlaySound(SB_Dano);

	Vida--;

	bCanMove = false;

	if (Vida <= 0.f)
	{
		const FVector Scale = GetSprite()->GetRelativeScale3D();

		GetSprite()->SetRelativeScale3D(FVector(2., Scale.Y, .2));

		Comp_Box_Chao->DestroyComponent();
		Comp_Box_Parede->DestroyComponent();
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		GetWorldTimerManager().SetTimer(TH_Morte, this, &ACoelhoZumbi::Morreu, 1.f);
		
		return 0.f;
	}

	if (IsValid(Mat_Inst_Dynamic))
	{
		Mat_Inst_Dynamic->SetVectorParameterValue(TEXT("Cor"), FLinearColor(.17f, .13f, 0.f));

		GetWorldTimerManager().SetTimerForNextTick([this]()
		{
			if (IsValid(Mat_Inst_Dynamic))
			{
				Mat_Inst_Dynamic->SetVectorParameterValue(TEXT("Cor"), FLinearColor::White);

				bCanMove = true;
			}
		});
	}

	return DamageAmount;
}

void ACoelhoZumbi::Morreu()
{
	PlaySound(SB_Die);

	Destroy();
}

void ACoelhoZumbi::PlaySound(USoundBase* Sound)
{
	if (!Sound || !Comp_Audio) return;

	Comp_Audio->SetSound(Sound);
	Comp_Audio->Play();
}

const TObjectPtr<UMaterialInstanceDynamic> ACoelhoZumbi::CreateMaterial()
{
	if (GetSprite()->GetMaterial(0))
	{
		UMaterialInterface* const BaseMaterial = GetSprite()->GetMaterial(0);

		if (BaseMaterial)
		{
			return GetSprite()->CreateDynamicMaterialInstance(0, BaseMaterial);
		}
	}
	return nullptr;
}
