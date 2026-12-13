#include "Character/Inimigo/InimigoPulador.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/CapsuleComponent.h"
#include "Character/Player/Cpp_Player.h"
#include "PaperZDAnimationComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "PaperFlipbookComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AInimigoPulador::AInimigoPulador()
{
	PrimaryActorTick.bCanEverTick = false;

	Vida = 3;
	Velocidade = 150.f;
	AlturaDoPulo = 225.f;
	StompTolerance = 10.f;

	SetRootComponent(GetCapsuleComponent());
	GetCapsuleComponent()->OnComponentBeginOverlap.AddDynamic(this, &AInimigoPulador::OnBeginOverlap);

	Comp_ParedeCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("Box Collision Parede"));
	Comp_ParedeCollision->SetupAttachment(GetRootComponent());
	Comp_ParedeCollision->OnComponentBeginOverlap.AddDynamic(this, &AInimigoPulador::OnParedeBeginOverlap);

	Comp_Animation = CreateDefaultSubobject<UPaperZDAnimationComponent>(TEXT("Animation Component"));

	Comp_Audio = CreateDefaultSubobject<UAudioComponent>(TEXT("Componente Audio"));
	Comp_Audio->SetupAttachment(RootComponent);

	GetCharacterMovement()->SetPlaneConstraintEnabled(true);
	GetCharacterMovement()->SetPlaneConstraintAxisSetting(EPlaneConstraintAxisSetting::X);
	GetCharacterMovement()->SetPlaneConstraintOrigin(FVector(-1.f, 0.f, 0.f));
	GetCharacterMovement()->bSnapToPlaneAtStart = true;

	Tags.Add("Inimigo");
}

void AInimigoPulador::BeginPlay()
{
	Super::BeginPlay();
	
	Direction = GetRootComponent()->GetRelativeRotation().Yaw > 0 ? 1 : -1;
	BoxExtent = FVector(10.f, 10.f, 10.f);
	BoxRotation = GetActorQuat();
	CollisionParams.AddIgnoredActor(this);
	CollisionShape = FCollisionShape::MakeBox(BoxExtent);
	Mat_Inst_Dynamic = CreateMaterial();

	SetDirectionRotation(Direction);

	GetWorldTimerManager().SetTimer(TH_Jump, this, &AInimigoPulador::Jump, FMath::RandRange(2.f, 3.5f), false, 1.f);
}

void AInimigoPulador::OnBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor != this)
	{
		PlaySound(SB_Land);

		if (ACpp_Player* const Player = Cast<ACpp_Player>(OtherActor))
		{
			const float PlayerFeet = Player->GetActorLocation().Z - Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			const float EnemyHead = GetActorLocation().Z + GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - StompTolerance;

			if (PlayerFeet <= EnemyHead)
			{
				Target = ETargetJump::Player;

				UGameplayStatics::ApplyDamage(OtherActor, 1.f, GetController(), this, UDamageType::StaticClass());

				GetWorldTimerManager().ClearTimer(TH_Jump);
				GetCharacterMovement()->StopMovementImmediately();
				Jump();
			}
			else
			{
				Player->LandOnEnemy(this);
			}
		}
		else
		{
			Target = ETargetJump::Mapa;
		}
	}
}

void AInimigoPulador::OnParedeBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor != this)
	{
		SetDirectionRotation(Direction *= -1);
	}
}

float AInimigoPulador::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	Vida--;

	if (Vida <= 0)
	{
		const FVector Scale = GetSprite()->GetRelativeScale3D();

		GetSprite()->SetRelativeScale3D(FVector(2., Scale.Y, .2));

		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		GetWorldTimerManager().SetTimer(TH_Morte, [this]() { Destroy(); }, 2.f, false);

		return 0.f;
	}

	if (IsValid(Mat_Inst_Dynamic))
	{
		Mat_Inst_Dynamic->SetVectorParameterValue(TEXT("Cor"), FLinearColor(.17f, .13f, 0.f));

		GetWorldTimerManager().SetTimerForNextTick([this] ()
		{
			if (IsValid(Mat_Inst_Dynamic))
			{
				Mat_Inst_Dynamic->SetVectorParameterValue(TEXT("Cor"), FLinearColor::White);
			}
		});
	}

	return DamageAmount;
}

void AInimigoPulador::Jump()
{ 
	if (!VerificarSeTemChao()) SetDirectionRotation(Direction *= -1);

	PlaySound(SB_Jump);

	float Gravidade = GetCharacterMovement()->GetGravityZ() * -1;
	float Vz0 = FMath::Sqrt(2.f * Gravidade * AlturaDoPulo);
	TempoDoPulo = (2.f * Vz0) / Gravidade;
	DistanciaDoPulo = Velocidade * TempoDoPulo;

	if (Target == ETargetJump::Player)
	{
		LaunchCharacter(FVector(0.f, 0.f, Vz0), false, true);
	}
	else
	{
		LaunchCharacter(FVector(0.f, DistanciaDoPulo * Direction, Vz0), true, true);
	}

	GetWorldTimerManager().SetTimer(TH_Jump, this, &AInimigoPulador::Jump, FMath::RandRange(1.5f, 3.5f));
}

bool AInimigoPulador::VerificarSeTemChao()
{
	StartLocation = GetActorLocation() + FVector(0.f, DistanciaDoPulo * TempoDoPulo * Direction, -40.f);
	EndLocation = StartLocation + FVector(0.f, 10.f * Direction, -10.f);

	bool bHit = GetWorld()->SweepSingleByChannel(HitResult, StartLocation, EndLocation, BoxRotation, ECC_WorldStatic, CollisionShape, CollisionParams);

	if (bHit)
	{
		return (HitResult.GetActor()->ActorHasTag("Mapa")) ? true : false;
	}
	return false;
}

void AInimigoPulador::SetDirectionRotation(int32 NewDirection)
{
	Direction = NewDirection;

	float YawRotation = (Direction > 0) ? -90.f : 90.f;
	FRotator NewRotation = FRotator(0.f, YawRotation, 0.f);

	USceneComponent* Root = GetRootComponent();

	if (!Root)
	{
		UE_LOG(LogTemp, Error, TEXT("SetDirectionRotation: RootComponent is null on %s!"), *GetName());
		return;
	}

	if (!Root->IsRegistered()) return;

	if (!Root->GetRelativeRotation().Equals(NewRotation, .01f))
	{
		Root->SetRelativeRotation(NewRotation, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void AInimigoPulador::PlaySound(USoundBase* Sound)
{
	if (!Sound || !Comp_Audio) return;

	Comp_Audio->SetSound(Sound);
	Comp_Audio->Play();
};

const TObjectPtr<UMaterialInstanceDynamic> AInimigoPulador::CreateMaterial()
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

void AInimigoPulador::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	GetWorldTimerManager().ClearAllTimersForObject(this);
	GetCapsuleComponent()->OnComponentBeginOverlap.RemoveAll(this);
	Comp_ParedeCollision->OnComponentBeginOverlap.RemoveAll(this);
}
