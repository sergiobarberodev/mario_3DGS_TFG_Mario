#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Scalability.h"
#include "TfgPlayerController.generated.h"

class ACharacter;
class AHotspotActor;
class ATfgFreeCamera;
enum class EHotspotType : uint8;

/** Una opción del menú de pausa. */
struct FTfgMenuItem
{
	FString Label;
	/** Explicación que aparece al elegirla. */
	FString Hint;
	TFunction<void()> Action;
	/** Título del grupo que empieza en esta opción, si empieza alguno. */
	FString Section;
	/** Muestra los perfiles gráficos y se cambia sin cerrar el menú. */
	bool bIsQuality = false;
};

/**
 * Teclas de la aplicación: E abre el hotspot que se mira, 1-3 llevan al hotspot de cada categoría, V alterna la
 * cámara libre, Tab las colisiones proxy, F9 guarda una medición, H oculta el HUD, T inicia el tour
 * automático (Mayús+T, en bucle), Q cambia el perfil gráfico y Esc o P abren el menú de pausa.
 * ATfgHUD dibuja el resultado. BP_FirstPersonPlayerController hereda de esta clase.
 */
UCLASS()
class TFG_3DGS_MARIOBG_API ATfgPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** Alcance de la tecla E, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hotspot")
	float InteractionDistance = 1000.f;

	/** Distancia al hotspot al ir a él con 1, 2 o 3, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hotspot")
	float ViewDistance = 300.f;

	/** Segundos que el tour se detiene en cada hotspot. Si su sonido dura más, espera a que termine. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tour")
	float TourStopSeconds = 6.f;

	/** Hotspot en el centro de la pantalla, o nullptr si no hay ninguno al alcance o lo tapa una pared. */
	AHotspotActor* FindHotspotInView() const;

	/** Hotspot cuya información se está mostrando, o nullptr. */
	AHotspotActor* GetOpenHotspot() const { return OpenHotspot.Get(); }

	bool IsFreeCamera() const { return FreeCamera != nullptr; }
	bool IsTouring() const { return TourStop != INDEX_NONE; }

	virtual void PlayerTick(float DeltaTime) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Opciones del menú de pausa. Está vacío mientras el menú está cerrado. */
	const TArray<FTfgMenuItem>& GetMenuItems() const { return MenuItems; }
	int32 GetSelectedMenuItem() const { return SelectedMenuItem; }
	void SelectMenuItem(int32 Index) { SelectedMenuItem = Index; }

protected:
	virtual void SetupInputComponent() override;

private:
	void Interact();
	void OpenOnly(AHotspotActor* Hotspot);
	void ToggleFreeCamera();
	bool EnterFreeCamera();
	void LeaveFreeCamera();
	void ToggleHUD();
	void GoToHotspot(EHotspotType Type);
	AHotspotActor* FindHotspot(EHotspotType Type) const;
	/** Busca un sitio libre a ViewDistance del hotspot y con él a la vista. Walker es nullptr para la cámara libre. */
	bool FindViewLocation(const AHotspotActor& Hotspot, const ACharacter* Walker, FVector& OutLocation) const;
	/** Deja caer la cápsula del personaje desde Top, hasta 5 m, y devuelve dónde quedaría de pie. */
	bool FindFloor(const ACharacter& Walker, const FVector& Top, FVector& OutLocation) const;

	void ToggleTour(bool bLoop);
	/** Prepara la parada Index o la siguiente que tenga hotspot. Devuelve false si no queda ninguna. */
	bool SetTourStop(int32 Index);
	void UpdateTour(float DeltaTime);
	void StopTour();
	/** Pasa al perfil gráfico siguiente (1) o al anterior (-1), dando la vuelta. */
	void StepQuality(int32 Step);
	void ChangeQuality();
	void ToggleProxyCollision();
	void SaveBenchmark();
	void ShowMessage(const FString& Message, bool bIsError = false) const;

	void OpenMenu();
	void CloseMenu();
	void MoveMenuSelection(int32 Step);
	/** Flechas izquierda y derecha: solo actúan sobre la calidad. */
	void ChangeMenuValue(int32 Step);
	void ClickMenu();
	/** Ejecuta la opción elegida. Todas cierran antes el menú, salvo la calidad. */
	void RunSelectedMenuItem();

	TWeakObjectPtr<AHotspotActor> OpenHotspot;

	/** Solo existe mientras se usa la cámara libre. */
	UPROPERTY()
	TObjectPtr<ATfgFreeCamera> FreeCamera;

	/** Personaje que espera, oculto, y hacia dónde miraba. */
	UPROPERTY()
	TObjectPtr<APawn> WalkingPawn;
	FRotator WalkingRotation;

	/** Teclas del menú. Mientras está abierto, bloquean todas las demás. */
	UPROPERTY()
	TObjectPtr<UInputComponent> MenuInput;

	TArray<FTfgMenuItem> MenuItems;
	int32 SelectedMenuItem = 0;
	bool bHideHUDAfterMenu = false;
	FTimerHandle BenchmarkTimer;

	/** Parada actual del tour, o INDEX_NONE si no está activo. */
	int32 TourStop = INDEX_NONE;
	bool bTourLoop = false;
	/** El tour empezó a pie, así que al acabar vuelve el personaje. */
	bool bTourFromWalking = false;
	bool bTourArrived = false;
	/** Segundos desde que empezó el trayecto o la espera. */
	float TourTime = 0.f;
	/** Hasta entonces se ignora el ratón, para que no cancele el tour nada más empezar. */
	double TourInputStart = 0.0;
	TWeakObjectPtr<AHotspotActor> TourHotspot;
	FVector TourLocation;
	FRotator TourRotation;

	/** Calidad que tenía el editor antes de cambiarla el juego. */
	TOptional<Scalability::FQualityLevels> EditorQuality;
};
