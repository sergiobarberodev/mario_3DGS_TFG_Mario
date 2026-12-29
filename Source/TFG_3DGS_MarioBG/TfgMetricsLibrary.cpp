#include "TfgMetricsLibrary.h"
#include "Engine/Engine.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameUserSettings.h"
#include "GaussianSplatComponent.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProxyCollisionActor.h"
#include "RHIGlobals.h"
#include "Scalability.h"
#include "UObject/UObjectIterator.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <dxgi1_4.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

// Medias que calcula el motor en UnrealEngine.cpp y que muestra "stat fps".
extern ENGINE_API float GAverageFPS;
extern ENGINE_API float GAverageMS;

#if PLATFORM_WINDOWS
/** Busca el adaptador DXGI de la GPU con la que renderiza Unreal (el portátil tiene dos). */
static IDXGIAdapter3* FindRenderAdapter()
{
	IDXGIFactory1* Factory = nullptr;
	if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&Factory))))
	{
		return nullptr;
	}

	IDXGIAdapter3* Result = nullptr;
	IDXGIAdapter1* Adapter = nullptr;
	for (uint32 Index = 0; !Result && Factory->EnumAdapters1(Index, &Adapter) == S_OK; ++Index)
	{
		DXGI_ADAPTER_DESC1 Desc;
		if (SUCCEEDED(Adapter->GetDesc1(&Desc)) && Desc.VendorId == GRHIVendorId && Desc.DeviceId == GRHIDeviceId)
		{
			Adapter->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&Result));
		}
		Adapter->Release();
	}

	Factory->Release();
	return Result;
}
#endif

float UTfgMetricsLibrary::GetCurrentFPS()
{
	return GAverageFPS;
}

float UTfgMetricsLibrary::GetFrameTimeMs()
{
	return GAverageMS;
}

int32 UTfgMetricsLibrary::GetUsedVRAM()
{
#if PLATFORM_WINDOWS
	// Se busca una sola vez y se conserva hasta que termina el proceso.
	static IDXGIAdapter3* const Adapter = FindRenderAdapter();

	DXGI_QUERY_VIDEO_MEMORY_INFO Info = {};
	if (Adapter && SUCCEEDED(Adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &Info)))
	{
		return static_cast<int32>(Info.CurrentUsage / (1024 * 1024));
	}
#endif
	return 0;
}

int32 UTfgMetricsLibrary::GetGaussianCount(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World)
	{
		return 0;
	}

	int64 Count = 0;
	for (TObjectIterator<UGaussianSplatComponent> It; It; ++It)
	{
		if (It->GetWorld() == World && It->IsRegistered() && It->GaussianSplatAsset)
		{
			Count += It->GaussianSplatAsset->Splats.SplatCount;
		}
	}
	return static_cast<int32>(FMath::Min<int64>(Count, MAX_int32));
}

bool UTfgMetricsLibrary::ExportBenchmarkSnapshotToCSV(const UObject* WorldContextObject, FString& FilePath)
{
	FilePath = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Benchmarks/benchmark.csv"));

	const FString OldHeader = TEXT("fecha_hora,mapa,fps_medios,frame_ms,vram_usada_mb,n_gaussianas");
	const FString Header = OldHeader + TEXT(",QualityPreset");

	FString Text;
	TArray<FString> Lines;
	if (!IFileManager::Get().FileExists(*FilePath))
	{
		Text = Header + TEXT("\n");
	}
	else if (FFileHelper::LoadFileToStringArray(Lines, *FilePath) && Lines.Num() > 0 && Lines[0] == OldHeader)
	{
		// Un CSV anterior a esta columna: se añade, vacía, a las mediciones que ya tenía.
		Lines[0] = Header;
		for (int32 Index = 1; Index < Lines.Num(); ++Index)
		{
			Lines[Index] += Lines[Index].IsEmpty() ? TEXT("") : TEXT(",");
		}
		if (!FFileHelper::SaveStringToFile(FString::Join(Lines, TEXT("\n")) + TEXT("\n"), *FilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			return false;
		}
	}
	Text += FString::Printf(TEXT("%s,%s,%.2f,%.3f,%d,%d,%s\n"),
		*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),
		*UGameplayStatics::GetCurrentLevelName(WorldContextObject),
		GetCurrentFPS(),
		GetFrameTimeMs(),
		GetUsedVRAM(),
		GetGaussianCount(WorldContextObject),
		*GetQualityPreset());

	return FFileHelper::SaveStringToFile(Text, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

/** Perfiles gráficos, con el nivel general de escalabilidad de Unreal al que corresponden. */
static const TPair<const TCHAR*, int32> QualityPresets[] = {
	{ TEXT("Bajo"), 0 }, // Low
	{ TEXT("Medio"), 1 }, // Medium
	{ TEXT("Alto"), 3 } // Epic
};

TArray<FString> UTfgMetricsLibrary::GetQualityPresetNames()
{
	TArray<FString> Names;
	for (const TPair<const TCHAR*, int32>& Preset : QualityPresets)
	{
		Names.Add(Preset.Key);
	}
	return Names;
}

FString UTfgMetricsLibrary::GetQualityPreset()
{
	const int32 Level = Scalability::GetQualityLevels().GetSingleQualityLevel();
	for (const TPair<const TCHAR*, int32>& Preset : QualityPresets)
	{
		if (Preset.Value == Level)
		{
			return Preset.Key;
		}
	}
	return TEXT("Personalizado");
}

void UTfgMetricsLibrary::SetQualityPreset(int32 Index)
{
	UGameUserSettings* const Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (Settings && Index >= 0 && Index < UE_ARRAY_COUNT(QualityPresets))
	{
		Settings->SetOverallScalabilityLevel(QualityPresets[Index].Value);
		Settings->ApplyNonResolutionSettings();
	}
}

bool UTfgMetricsLibrary::ToggleProxyCollisionVisibility(const UObject* WorldContextObject)
{
	TArray<AActor*> ProxyActors;
	UGameplayStatics::GetAllActorsWithTag(WorldContextObject, AProxyCollisionActor::ProxyTag, ProxyActors);

	const bool bAnyVisible = ProxyActors.ContainsByPredicate([](const AActor* Actor) { return !Actor->IsHidden(); });
	for (AActor* Actor : ProxyActors)
	{
		Actor->SetActorHiddenInGame(bAnyVisible);
	}

	return !bAnyVisible && ProxyActors.Num() > 0;
}
