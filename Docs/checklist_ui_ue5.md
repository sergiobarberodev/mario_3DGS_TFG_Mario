# Checklist de UI en UE 5.7.4

Los nombres entre `< >` son de ejemplo: cámbialos por los de `HotspotActor.h` y `TfgMetricsLibrary.h`.

## 0. Comprueba el C++

- [ ] Los datos de `AHotspotActor` llevan `UPROPERTY(EditAnywhere, BlueprintReadOnly)`.
- [ ] `UTfgMetricsLibrary` hereda de `UBlueprintFunctionLibrary` y sus funciones son `static` con `UFUNCTION(BlueprintPure)` o `UFUNCTION(BlueprintCallable)`.

## 1. `AHotspotActor` → `WBP_Hotspot`

- [ ] Crea `WBP_Hotspot` con dos TextBlock: `Txt_Titulo` y `Txt_Descripcion` (marca **Is Variable**).
- [ ] Añade en el widget la función `SetHotspotInfo(Titulo: Text, Descripcion: Text)` y llama a **SetText** en cada TextBlock.
- [ ] Crea `BP_Hotspot`, un Blueprint hijo de `AHotspotActor`.
- [ ] Añade estos componentes, salvo los que ya cree tu clase C++:
  - **Widget** `HotspotWidget`: Widget Class = `WBP_Hotspot`, Space = **Screen**, Draw at Desired Size = activado.
  - **Sphere Collision** `Zona`: radio 200, Collision Preset = **Trigger**.
- [ ] En **BeginPlay**: `HotspotWidget` → **Get User Widget Object** → **Cast To WBP_Hotspot** → `SetHotspotInfo(<Titulo>, <Descripcion>)`. Después, `HotspotWidget` → **Set Visibility** (false).
- [ ] En **On Component Begin Overlap** de `Zona`: si `Other Actor` es igual a **Get Player Pawn**, usa **Set Visibility** (true) en `HotspotWidget`.
- [ ] En **On Component End Overlap**: la misma comprobación y **Set Visibility** (false).
- [ ] Coloca `BP_Hotspot` en el nivel y rellena sus textos en **Details**.

## 2. `UTfgMetricsLibrary` → `WBP_Metrics`

- [ ] Crea `WBP_Metrics` con un TextBlock por métrica (marca **Is Variable**).
- [ ] Añade la función `UpdateMetrics` y conecta cada métrica con **Format Text** → **SetText**:

| TextBlock | Función de `UTfgMetricsLibrary` | Formato |
|---|---|---|
| `Txt_FPS` | `<GetAverageFPS>` | `{0} FPS` |
| `Txt_VRAM` | `<GetUsedVRAM>` | `{0} MB` |
| `Txt_Gaussianas` | `<GetGaussianCount>` | `{0} gaussianas` |

- [ ] En **Event Construct**: llama a `UpdateMetrics` y repítela con **Set Timer by Function Name** (Time = 0.25, Looping = activado).

## 3. Activar y desactivar con `Tab`

- [ ] Crea la Input Action `IA_ToggleMetrics` (Digital) y asígnale `Tab` en tu Input Mapping Context.
- [ ] En **BeginPlay** de tu PlayerController: **Create Widget** (`WBP_Metrics`) → guárdalo en `MetricsWidget` → **Add to Viewport** → **Set Visibility** (Collapsed).
- [ ] En `IA_ToggleMetrics` (**Started**): si **Get Visibility** de `MetricsWidget` es Collapsed, cambia a **Not Hit-Testable (Self & All Children)**. Si no, cambia a Collapsed.
- [ ] Usa **Set Input Mode Game Only**. Con el foco en la UI, `Tab` salta entre controles y no llega al PlayerController.

## 4. Prueba final

- [ ] Al entrar en `Zona` aparece `WBP_Hotspot`, y al salir desaparece.
- [ ] `Tab` muestra y oculta `WBP_Metrics` sin mostrar el cursor.
- [ ] `Txt_FPS` se parece al valor de `stat fps`. Anota el resultado en `Docs/benchmark_log.csv`.
