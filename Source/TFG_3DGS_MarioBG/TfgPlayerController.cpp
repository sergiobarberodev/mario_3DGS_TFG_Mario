#include "TfgPlayerController.h"
#include "Components/InputComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "HotspotActor.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "TfgFreeCamera.h"
#include "TfgHUD.h"
#include "TfgMetricsLibrary.h"
#include "TimerManager.h"

void ATfgPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ATfgPlayerController::Interact);
	InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ATfgPlayerController::ToggleProxyCollision);
	InputComponent->BindKey(EKeys::F9, IE_Pressed, this, &ATfgPlayerController::SaveBenchmark);
	InputComponent->BindKey(EKeys::V, IE_Pressed, this, &ATfgPlayerController::ToggleFreeCamera);
	InputComponent->BindKey(EKeys::H, IE_Pressed, this, &ATfgPlayerController::ToggleHUD);
	InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &ATfgPlayerController::ChangeQuality);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ATfgPlayerController::OpenMenu);
	InputComponent->BindKey(EKeys::P, IE_Pressed, this, &ATfgPlayerController::OpenMenu); // En el editor, Esc detiene el Play

	const TPair<FKey, EHotspotType> Shortcuts[] = {
		{ EKeys::One, EHotspotType::Historia },
		{ EKeys::Two, EHotspotType::Arquitectura },
		{ EKeys::Three, EHotspotType::DetalleTecnico }
	};
	for (const TPair<FKey, EHotspotType>& Shortcut : Shortcuts)
	{
		FInputKeyBinding Binding(FInputChord(Shortcut.Key), IE_Pressed);
		Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &ATfgPlayerController::GoToHotspot, Shortcut.Value);
		InputComponent->KeyBindings.Add(MoveTemp(Binding));
	}

	for (const bool bLoop : { false, true })
	{
		FInputKeyBinding Binding(FInputChord(EKeys::T, bLoop, false, false, false), IE_Pressed); // Con Mayús, en bucle
		Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &ATfgPlayerController::ToggleTour, bLoop);
		InputComponent->KeyBindings.Add(MoveTemp(Binding));
	}

	MenuInput = NewObject<UInputComponent>(this, TEXT("MenuInput"));
	MenuInput->bBlockInput = true;
	MenuInput->BindKey(EKeys::Escape, IE_Pressed, this, &ATfgPlayerController::CloseMenu);
	MenuInput->BindKey(EKeys::P, IE_Pressed, this, &ATfgPlayerController::CloseMenu);
	MenuInput->BindKey(EKeys::Enter, IE_Pressed, this, &ATfgPlayerController::RunSelectedMenuItem);
	MenuInput->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ATfgPlayerController::ClickMenu);
	for (const TPair<FKey, int32>& Arrow : { TPair<FKey, int32>(EKeys::Up, -1), TPair<FKey, int32>(EKeys::Down, 1) })
	{
		FInputKeyBinding Binding(FInputChord(Arrow.Key), IE_Pressed);
		Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &ATfgPlayerController::MoveMenuSelection, Arrow.Value);
		MenuInput->KeyBindings.Add(MoveTemp(Binding));
	}
	for (const TPair<FKey, int32>& Arrow : { TPair<FKey, int32>(EKeys::Left, -1), TPair<FKey, int32>(EKeys::Right, 1) })
	{
		FInputKeyBinding Binding(FInputChord(Arrow.Key), IE_Pressed);
		Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &ATfgPlayerController::ChangeMenuValue, Arrow.Value);
		MenuInput->KeyBindings.Add(MoveTemp(Binding));
	}
	for (FInputKeyBinding& Binding : MenuInput->KeyBindings)
	{
		Binding.bExecuteWhenPaused = true;
	}
}

void ATfgPlayerController::OpenMenu()
{
	// Sin ATfgHUD el menú no se vería y el juego parecería bloqueado.
	if (!GetHUD<ATfgHUD>() || !SetPause(true))
	{
		return;
	}

	const bool bLeavesFreeCamera = IsFreeCamera() && !(IsTouring() && bTourFromWalking);
	MenuItems = {
		{ TEXT("Reanudar"), TEXT("Vuelve a la visita."), [] {} },
		{ TEXT("Historia"), TEXT("Te lleva al punto de interés de Historia."), [this] { GoToHotspot(EHotspotType::Historia); }, TEXT("RECORRIDO") },
		{ TEXT("Arquitectura"), TEXT("Te lleva al punto de interés de Arquitectura."), [this] { GoToHotspot(EHotspotType::Arquitectura); } },
		{ TEXT("Detalle técnico"), TEXT("Te lleva al punto de interés de Detalle técnico."), [this] { GoToHotspot(EHotspotType::DetalleTecnico); } },
		{ IsTouring() ? TEXT("Detener el tour") : TEXT("Tour automático"), TEXT("La cámara recorre sola los puntos de interés."), [this] { ToggleTour(false); } },
		{ bLeavesFreeCamera ? TEXT("Volver a primera persona") : TEXT("Cámara libre"), bLeavesFreeCamera ? TEXT("Recupera al personaje donde lo dejaste.") : TEXT("Vuela por la escena sin colisiones."), [this] { ToggleFreeCamera(); }, TEXT("VISUALIZACIÓN") },
		{ TEXT("Mostrar u ocultar colisiones"), TEXT("Enseña las cajas invisibles que sostienen al visitante."), [this] { ToggleProxyCollision(); } },
		{ TEXT("Calidad"), TEXT("Cambia la calidad gráfica al momento, sin salir del menú."), [this] { StepQuality(1); }, FString(), true },
		// Espera un segundo para medir la escena y no el menú.
		{ TEXT("Exportar medición"), TEXT("Guarda los FPS, la VRAM y las gaussianas en el CSV."), [this] { GetWorldTimerManager().SetTimer(BenchmarkTimer, this, &ATfgPlayerController::SaveBenchmark, 1.f); }, TEXT("APLICACIÓN") },
		{ TEXT("Salir"), TEXT("Cierra la aplicación."), [this] { UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); } }
	};
	SelectedMenuItem = 0;

	bHideHUDAfterMenu = !MyHUD->bShowHUD;
	MyHUD->bShowHUD = true;
	PushInputComponent(MenuInput);
	SetShowMouseCursor(true);
	SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
}

void ATfgPlayerController::CloseMenu()
{
	MenuItems.Reset();
	PopInputComponent(MenuInput);
	SetShowMouseCursor(false);
	SetInputMode(FInputModeGameOnly());
	MyHUD->bShowHUD = !bHideHUDAfterMenu;
	SetPause(false);
	TourInputStart = GetWorld()->GetRealTimeSeconds() + 0.3;
}

void ATfgPlayerController::MoveMenuSelection(int32 Step)
{
	SelectedMenuItem = (SelectedMenuItem + Step + MenuItems.Num()) % MenuItems.Num();
}

void ATfgPlayerController::ChangeMenuValue(int32 Step)
{
	if (MenuItems[SelectedMenuItem].bIsQuality)
	{
		StepQuality(Step);
	}
}

void ATfgPlayerController::ClickMenu()
{
	const int32 Preset = GetHUD<ATfgHUD>()->FindQualityUnderMouse();
	if (Preset != INDEX_NONE)
	{
		UTfgMetricsLibrary::SetQualityPreset(Preset);
		return;
	}
	const int32 Index = GetHUD<ATfgHUD>()->FindMenuItemUnderMouse();
	if (MenuItems.IsValidIndex(Index))
	{
		SelectedMenuItem = Index;
		RunSelectedMenuItem();
	}
}

void ATfgPlayerController::RunSelectedMenuItem()
{
	const TFunction<void()> Action = MenuItems[SelectedMenuItem].Action;
	if (!MenuItems[SelectedMenuItem].bIsQuality)
	{
		CloseMenu();
	}
	Action();
}

AHotspotActor* ATfgPlayerController::FindHotspotInView() const
{
	FVector Start;
	FRotator Rotation;
	GetPlayerViewPoint(Start, Rotation);
	const FVector Direction = Rotation.Vector();
	const FVector End = Start + Direction * InteractionDistance;

	// La esfera de los hotspots no bloquea ningún canal, así que se busca por tipo de objeto.
	FCollisionObjectQueryParams ObjectTypes(ECC_WorldDynamic);
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldStatic);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(TfgInteract), false, GetPawn());

	TArray<FHitResult> Hits;
	GetWorld()->LineTraceMultiByObjectType(Hits, Start, End, ObjectTypes, Params);

	// Las esferas son grandes y se solapan: de las que cruza el rayo, vale la que está más centrada en la mira.
	AHotspotActor* Best = nullptr;
	double BestAlignment = -1.0;
	for (const FHitResult& Hit : Hits)
	{
		if (AHotspotActor* Hotspot = Cast<AHotspotActor>(Hit.GetActor()))
		{
			const double Alignment = (Hotspot->GetActorLocation() - Start).GetSafeNormal() | Direction;
			if (Alignment > BestAlignment)
			{
				Best = Hotspot;
				BestAlignment = Alignment;
			}
			continue;
		}
		const UPrimitiveComponent* Component = Hit.GetComponent();
		if (Component && Component->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block)
		{
			break; // Una pared tapa lo que haya detrás
		}
	}
	return Best;
}

void ATfgPlayerController::Interact()
{
	AHotspotActor* const Previous = OpenHotspot.Get();
	AHotspotActor* const Target = FindHotspotInView();

	// Pulsar E otra vez, o sin mirar a ninguno, cierra el que estuviera abierto.
	OpenOnly(Target != Previous ? Target : nullptr);
	if (!Previous && !Target)
	{
		ShowMessage(TEXT("No hay ningún hotspot delante"));
	}
}

void ATfgPlayerController::OpenOnly(AHotspotActor* Hotspot)
{
	if (AHotspotActor* const Previous = OpenHotspot.Get())
	{
		Previous->StopAudio();
	}
	OpenHotspot = Hotspot;
	if (Hotspot)
	{
		Hotspot->PlayAudio();
	}
}

void ATfgPlayerController::ToggleFreeCamera()
{
	StopTour();
	if (FreeCamera)
	{
		LeaveFreeCamera();
		ShowMessage(TEXT("Modo: Primera persona"));
	}
	else if (EnterFreeCamera())
	{
		ShowMessage(TEXT("Modo: Cámara libre"));
	}
}

bool ATfgPlayerController::EnterFreeCamera()
{
	APawn* const Walker = GetPawn();
	if (!Walker)
	{
		return false;
	}
	FVector Location;
	FRotator Rotation;
	GetPlayerViewPoint(Location, Rotation);
	ATfgFreeCamera* const NewCamera = GetWorld()->SpawnActor<ATfgFreeCamera>(Location, FRotator::ZeroRotator);
	if (!NewCamera)
	{
		return false;
	}
	NewCamera->SetFieldOfView(PlayerCameraManager->GetFOVAngle());

	WalkingPawn = Walker;
	WalkingRotation = GetControlRotation();
	FreeCamera = NewCamera;
	Walker->SetActorHiddenInGame(true); // Para que el cuerpo no salga en las capturas
	Possess(NewCamera);
	SetControlRotation(WalkingRotation);
	return true;
}

void ATfgPlayerController::LeaveFreeCamera()
{
	if (!IsValid(WalkingPawn))
	{
		return;
	}
	WalkingPawn->SetActorHiddenInGame(false);
	Possess(WalkingPawn);
	SetControlRotation(WalkingRotation);
	FreeCamera->Destroy();
	FreeCamera = nullptr;
	WalkingPawn = nullptr;
}

void ATfgPlayerController::ToggleHUD()
{
	if (MyHUD)
	{
		MyHUD->ShowHUD();
	}
}

AHotspotActor* ATfgPlayerController::FindHotspot(EHotspotType Type) const
{
	for (TActorIterator<AHotspotActor> It(GetWorld()); It; ++It)
	{
		if (It->HotspotType == Type)
		{
			return *It;
		}
	}
	return nullptr;
}

void ATfgPlayerController::GoToHotspot(EHotspotType Type)
{
	StopTour();

	const AHotspotActor* const Hotspot = FindHotspot(Type);
	APawn* const Traveller = GetPawn();
	if (!Hotspot || !Traveller)
	{
		ShowMessage(TEXT("No hay ningún hotspot de esa categoría"), true);
		return;
	}

	const ACharacter* const Walker = Cast<ACharacter>(Traveller);
	FVector Location;
	if (!FindViewLocation(*Hotspot, Walker, Location) || !Traveller->TeleportTo(Location, Traveller->GetActorRotation()))
	{
		ShowMessage(TEXT("No hay suelo libre junto al hotspot. Prueba con la cámara libre [V]"), true);
		return;
	}
	if (Walker)
	{
		Walker->GetCharacterMovement()->StopMovementImmediately();
	}
	SetControlRotation((Hotspot->GetActorLocation() - Traveller->GetPawnViewLocation()).Rotation());
	PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.4f, FLinearColor::Black); // Suaviza el salto

	if (OpenHotspot != Hotspot)
	{
		OpenOnly(nullptr);
	}
	ShowMessage(Hotspot->GetTypeName().ToString() + TEXT(": ") + Hotspot->Title.ToString());
}

bool ATfgPlayerController::FindViewLocation(const AHotspotActor& Hotspot, const ACharacter* Walker, FVector& OutLocation) const
{
	const FVector Target = Hotspot.GetActorLocation();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(TfgViewLocation), false, GetPawn());
	bool bFound = false;

	// Primero, el lado desde el que se mira en el sentido de la flecha del hotspot. Si no sirve, se rodea.
	for (const float Angle : { 0.f, 45.f, -45.f, 90.f, -90.f, 135.f, -135.f, 180.f })
	{
		const FVector Side = FRotator(0.f, Hotspot.GetActorRotation().Yaw + Angle, 0.f).Vector();
		FVector Candidate = Target - Side * ViewDistance;
		FVector Eyes = Candidate;
		if (Walker)
		{
			const FVector Top = Candidate + FVector(0.f, 0.f, Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
			if (!FindFloor(*Walker, Top, Candidate))
			{
				continue;
			}
			Eyes = Candidate + FVector(0.f, 0.f, Walker->BaseEyeHeight);
		}

		const bool bVisible = !GetWorld()->LineTraceTestByChannel(Eyes, Target, ECC_Visibility, Params);
		if (bVisible || !bFound)
		{
			OutLocation = Candidate;
			bFound = true;
		}
		if (bVisible)
		{
			break;
		}
	}
	return bFound;
}

bool ATfgPlayerController::FindFloor(const ACharacter& Walker, const FVector& Top, FVector& OutLocation) const
{
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(TfgFindFloor), false, &Walker);
	FHitResult Floor;
	if (!GetWorld()->SweepSingleByChannel(Floor, Top, Top - FVector(0.f, 0.f, 500.f), FQuat::Identity, ECC_Pawn, Walker.GetCapsuleComponent()->GetCollisionShape(), Params)
		|| Floor.bStartPenetrating || !Walker.GetCharacterMovement()->IsWalkable(Floor))
	{
		return false;
	}
	OutLocation = Floor.Location + FVector(0.f, 0.f, 2.f);
	return true;
}

void ATfgPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	if (IsTouring())
	{
		UpdateTour(DeltaTime);
	}
}

void ATfgPlayerController::ToggleTour(bool bLoop)
{
	if (IsTouring())
	{
		StopTour();
		ShowMessage(TEXT("Tour cancelado"));
		return;
	}

	const bool bWasWalking = !FreeCamera;
	if (!SetTourStop(0))
	{
		ShowMessage(TEXT("No hay hotspots para el tour"), true);
		return;
	}
	if (bWasWalking && !EnterFreeCamera())
	{
		TourStop = INDEX_NONE;
		return;
	}
	OpenOnly(nullptr);
	FreeCamera->bReadsInput = false;
	bTourFromWalking = bWasWalking;
	bTourLoop = bLoop;
	TourInputStart = GetWorld()->GetRealTimeSeconds() + 0.3;
}

bool ATfgPlayerController::SetTourStop(int32 Index)
{
	static const EHotspotType Order[] = { EHotspotType::Historia, EHotspotType::Arquitectura, EHotspotType::DetalleTecnico };
	for (; Index < UE_ARRAY_COUNT(Order); ++Index)
	{
		AHotspotActor* const Hotspot = FindHotspot(Order[Index]);
		if (Hotspot && FindViewLocation(*Hotspot, nullptr, TourLocation))
		{
			TourStop = Index;
			TourHotspot = Hotspot;
			TourRotation = (Hotspot->GetActorLocation() - TourLocation).Rotation();
			TourTime = 0.f;
			bTourArrived = false;
			return true;
		}
	}
	return false;
}

void ATfgPlayerController::UpdateTour(float DeltaTime)
{
	float MouseX = 0.f;
	float MouseY = 0.f;
	GetInputMouseDelta(MouseX, MouseY);
	const bool bMoved = FMath::Abs(MouseX) + FMath::Abs(MouseY) > 0.2f // Unas 3 cuentas del ratón: ignora un roce de la mesa
		|| IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::D);
	if (bMoved && GetWorld()->GetRealTimeSeconds() > TourInputStart)
	{
		StopTour();
		ShowMessage(TEXT("Tour cancelado"));
		return;
	}

	TourTime += DeltaTime;
	AHotspotActor* const Hotspot = TourHotspot.Get();
	if (!bTourArrived)
	{
		// Arranca poco a poco y no pasa de 15 m/s, para que los trayectos largos no mareen.
		const float InterpSpeed = 1.8f * FMath::Min(1.f, TourTime / 1.5f);
		const FVector Current = FreeCamera->GetActorLocation();
		const FVector Step = FMath::VInterpTo(Current, TourLocation, DeltaTime, InterpSpeed) - Current;
		FreeCamera->SetActorLocation(Current + Step.GetClampedToMaxSize(1500.0 * DeltaTime));
		SetControlRotation(FMath::RInterpTo(GetControlRotation(), TourRotation, DeltaTime, InterpSpeed));

		if (FVector::Dist(FreeCamera->GetActorLocation(), TourLocation) < 5.0 && GetControlRotation().Equals(TourRotation, 0.5))
		{
			bTourArrived = true;
			TourTime = 0.f;
			OpenOnly(Hotspot);
		}
	}
	else if (TourTime >= FMath::Max(TourStopSeconds, Hotspot ? Hotspot->GetAudioDuration() : 0.f))
	{
		OpenOnly(nullptr);
		if (!SetTourStop(TourStop + 1) && !(bTourLoop && SetTourStop(0)))
		{
			StopTour();
			ShowMessage(TEXT("Tour terminado"));
		}
	}
}

void ATfgPlayerController::StopTour()
{
	if (!IsTouring())
	{
		return;
	}
	TourStop = INDEX_NONE;
	OpenOnly(nullptr);
	FreeCamera->bReadsInput = true;
	if (!bTourFromWalking)
	{
		return;
	}

	// El personaje aparece bajo la cámara, mirando igual. Si ahí no hay suelo, vuelve a donde estaba.
	ACharacter* const Walker = Cast<ACharacter>(WalkingPawn);
	FVector Location;
	if (Walker && FindFloor(*Walker, FreeCamera->GetActorLocation(), Location) && Walker->TeleportTo(Location, Walker->GetActorRotation()))
	{
		Walker->GetCharacterMovement()->StopMovementImmediately();
		WalkingRotation = GetControlRotation();
	}
	LeaveFreeCamera();
}

void ATfgPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (GIsEditor)
	{
		EditorQuality = Scalability::GetQualityLevels();
	}

	// Unreal recuerda el último perfil usado. Se empieza siempre en Alto para no llevarse una sorpresa.
	UTfgMetricsLibrary::SetQualityPreset(UTfgMetricsLibrary::GetQualityPresetNames().Num() - 1);
}

void ATfgPlayerController::StepQuality(int32 Step)
{
	const TArray<FString> Names = UTfgMetricsLibrary::GetQualityPresetNames();
	const int32 Current = Names.Find(UTfgMetricsLibrary::GetQualityPreset());
	// Desde una calidad personalizada se empieza por un extremo.
	UTfgMetricsLibrary::SetQualityPreset(Current == INDEX_NONE ? (Step > 0 ? 0 : Names.Num() - 1) : (Current + Step + Names.Num()) % Names.Num());
}

void ATfgPlayerController::ChangeQuality()
{
	StepQuality(1);
	ShowMessage(TEXT("Calidad gráfica: ") + UTfgMetricsLibrary::GetQualityPreset());
}

void ATfgPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// La escalabilidad es global: sin esto, el visor del editor se quedaría con el perfil elegido en el juego.
	if (EditorQuality.IsSet())
	{
		Scalability::SetQualityLevels(EditorQuality.GetValue());
	}
	Super::EndPlay(EndPlayReason);
}

void ATfgPlayerController::ToggleProxyCollision()
{
	const bool bVisible = UTfgMetricsLibrary::ToggleProxyCollisionVisibility(this);
	ShowMessage(bVisible ? TEXT("Colisiones ProxyCollision: visibles") : TEXT("Colisiones ProxyCollision: ocultas"));
}

void ATfgPlayerController::SaveBenchmark()
{
	FString FilePath;
	if (UTfgMetricsLibrary::ExportBenchmarkSnapshotToCSV(this, FilePath))
	{
		ShowMessage(TEXT("Benchmark guardado en ") + FPaths::GetCleanFilename(FilePath) + TEXT(" (calidad: ") + UTfgMetricsLibrary::GetQualityPreset() + TEXT(")"));
	}
	else
	{
		ShowMessage(TEXT("No se ha guardado. ¿Está abierto el CSV en Excel?"), true);
	}
}

void ATfgPlayerController::ShowMessage(const FString& Message, bool bIsError) const
{
	if (ATfgHUD* Hud = GetHUD<ATfgHUD>())
	{
		Hud->ShowMessage(Message, bIsError);
	}
}
