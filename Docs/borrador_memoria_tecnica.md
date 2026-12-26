# Borrador de la memoria técnica

Los datos marcados como `[PENDIENTE CAPTURA PITIEGUA]` dependen de la captura final. Las demás cifras salen del código del proyecto, del código del motor o de pruebas ya hechas.

## 1. Arquitectura del proyecto en Unreal Engine 5.7.4

La aplicación es un proyecto de Unreal Engine 5.7.4 creado a partir de la plantilla First Person. De ella conservo el personaje, el movimiento y Enhanced Input. Sobre esa base he añadido un módulo propio de C++, `TFG_3DGS_MarioBG`, y el plugin StarLightGS, que importa y dibuja los splats.

He separado el trabajo entre C++ y Blueprints con un criterio concreto. En C++ está lo que necesita acceder al motor o debe comportarse igual en todos los niveles: los datos de los hotspots, las métricas, la colisión, el HUD y las teclas. En Blueprints queda lo que ya traía la plantilla: el personaje, el movimiento y el modo de juego.

| Elemento | Dónde está | Motivo |
|---|---|---|
| Datos y audio de los hotspots | C++ (`AHotspotActor`) | Todos los hotspots comparten la misma estructura |
| HUD y ventana de información | C++ (`ATfgHUD`) | Funciona en cualquier nivel sin crear widgets |
| Teclas y saltos a hotspots | C++ (`ATfgPlayerController`) | `BP_FirstPersonPlayerController` hereda de esta clase y conserva el movimiento |
| FPS, VRAM y número de gaussianas | C++ (`UTfgMetricsLibrary`) | Blueprint no tiene acceso a DXGI ni a los datos del plugin |
| Cámara libre | C++ (`ATfgFreeCamera`) | Permite enseñar el splat desde ángulos imposibles a pie |
| Colisión de los splats | C++ (`AProxyCollisionActor`) | La configuración correcta viene puesta y no depende de cada nivel |

`AHotspotActor::OnInteract` queda como punto de ampliación. Está declarado como `BlueprintImplementableEvent` y `BlueprintCallable`, así que un Blueprint hijo puede definir una ventana distinta sin tocar el C++.

El módulo es de tipo `Runtime`, así que se incluye en la aplicación empaquetada. Tiene dos targets, uno de juego y otro de editor, ambos con `BuildSettingsVersion.V6` y el orden de inclusión de la versión 5.7.

El repositorio se organiza así:

| Carpeta | Contenido |
|---|---|
| `Source/TFG_3DGS_MarioBG/` | Módulo de C++ |
| `Plugins/StarLightGS/` | Código del plugin |
| `Content/_TFG/` | Contenido propio, separado del de la plantilla |
| `Config/` | Ajustes del motor |
| `Tools/` | Preparación de las fotos y los vídeos antes de COLMAP |
| `Docs/` | Guías y registros de pruebas |

Los splats (`.ply`, `.spz`, `.sog` y `Content/_TFG/Splats/`) están excluidos de Git por su tamaño. Tampoco versiono los binarios, por lo que quien clone el repositorio tiene que compilar el proyecto y copiar los splats aparte.

## 2. Integración de StarLightGS

StarLightGS es un plugin de código abierto de CoSTAR National Lab, con licencia MIT. Requiere Unreal Engine 5.7 o posterior y su descriptor lo marca como versión beta. Lo he incluido como plugin de proyecto, con su código fuente, para que se compile junto al resto y la versión quede fijada en el repositorio.

Tiene tres módulos:

| Módulo | Tipo | Función |
|---|---|---|
| `GaussiansRenderer` | Runtime, carga en `PostConfigInit` | Shaders, ordenación en GPU y dibujado |
| `Gaussians` | Runtime | Asset (`UGSplatAsset`), componente (`UGaussianSplatComponent`) y volúmenes de recorte |
| `GaussiansEditor` | Editor | Importación y exportación de `.ply` |

### 2.1 Importación

El importador lee la posición, la rotación, la escala, la opacidad y el color de cada gaussiana. Por defecto escala el modelo por 100, para pasar de metros a centímetros, y cambia los ejes al sistema de Unreal.

Hay dos limitaciones que afectan a este trabajo:

- Los armónicos esféricos de orden superior todavía no están soportados. El color de cada gaussiana es constante y no cambia con el punto de vista, así que se pierden los reflejos que recoge el entrenamiento.
- La reiluminación necesita una normal por gaussiana, además de los valores de metalicidad y rugosidad. Un `.ply` de entrenamiento estándar no los incluye, por lo que se muestra con la luz que había durante la captura.

### 2.2 Dibujado

El plugin se engancha al renderizador con una `FSceneViewExtension`. Los splats que se pueden reiluminar se escriben en el GBuffer después del pase base. Los que no, se dibujan sobre el color de la escena justo antes del posprocesado, comparando su profundidad con la de las mallas. Por eso una malla opaca tapa correctamente a un splat.

En cada fotograma, las gaussianas visibles se proyectan a pantalla, se ordenan por profundidad con un radix sort en GPU y se mezclan.

### 2.3 Coste de memoria

A partir del código he calculado dos costes distintos en la GPU:

- **Datos de la escena.** Cada gaussiana sin reiluminación ocupa 56 bytes: 12 de posición, 12 de escala, 16 de rotación y 16 de color y opacidad. Un millón ocupa unos 53 MiB.
- **Buffers de trabajo.** Suman 68 bytes por gaussiana, pero no se dimensionan con las que hay en la escena, sino con la variable `r.Gaussians.MaxSplats`. Con su valor por defecto, 5 000 000, son unos 324 MiB aunque la escena sea pequeña.

Lo he comprobado con un splat sintético de 7 381 gaussianas, a 1280 × 720:

| `r.Gaussians.MaxSplats` | VRAM del proceso | Imagen |
|---|---|---|
| 5 000 000 (por defecto) | 2 052 MB | Referencia |
| 1 000 000 | 1 797 MB | Igual que la referencia |
| 100 000 | 1 798 MB | Falta una franja de gaussianas en un borde |

Con 1 000 000 se liberan 255 MB y la imagen no cambia. Son menos que los 324 MiB calculados, algo esperable porque Unreal reutiliza la memoria temporal entre pases. Con 100 000 no se libera más memoria y se pierden gaussianas, aunque el límite sigue muy por encima de las 7 381 de la escena. Por eso, después de cambiar este valor hay que comparar la imagen, además de dejar margen sobre el número real.

Valor elegido para la escena final: `[PENDIENTE CAPTURA PITIEGUA]`.

### 2.4 Dependencias en `Build.cs`

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
PrivateDependencyModuleNames.AddRange(new string[] { "RHI", "GameplayTags", "Gaussians", "GaussiansRenderer" });

if (Target.Platform == UnrealTargetPlatform.Win64)
{
    PublicSystemLibraries.Add("dxgi.lib");
}
```

- `Gaussians` y `GaussiansRenderer` dan acceso al componente y a los datos de los splats, que uso para contar gaussianas.
- `GameplayTags` es necesario porque la cabecera pública del componente usa `FGameplayTagContainer`.
- `RHI` identifica la GPU con la que está dibujando Unreal.
- `dxgi.lib` permite consultar la VRAM y solo se enlaza en Windows.

Las dependencias del plugin son privadas: ninguna cabecera pública del módulo expone sus tipos. La consecuencia es que el módulo no compila si falta StarLightGS.

## 3. Optimización de VRAM y rendimiento

El equipo de desarrollo es un portátil con una RTX 4060 Laptop de 8 GB (8 188 MiB). En esa memoria tienen que caber los splats, los buffers de trabajo del plugin, los recursos de Unreal y, durante el desarrollo, el propio editor.

He modificado estos valores en `[/Script/Engine.RendererSettings]`, dentro de `Config/DefaultEngine.ini`:

| Variable | Antes | Ahora | Efecto |
|---|---|---|---|
| `r.RayTracing` | True | False | No se crean estructuras de aceleración ni shaders de trazado de rayos |
| `r.RayTracing.RayTracingProxies.ProjectEnabled` | True | False | No se generan mallas auxiliares para el trazado de rayos |
| `r.TSR.History.ScreenPercentage` | 200 en calidad Épica | 100 | El historial de TSR tiene la resolución de salida, con cuatro veces menos píxeles |
| `r.Shadow.Virtual.MaxPhysicalPages` | 4096 en calidad Épica | 2048 | Reduce a la mitad la reserva de sombras virtuales |
| `r.Streaming.LimitPoolSizeToVRAM` | 0 en calidad Épica | 1 | El almacén de texturas no supera la VRAM disponible |

Los tres últimos valores los controla normalmente la escalabilidad del motor. Al fijarlos en la configuración del proyecto tienen más prioridad y no cambian con el nivel de calidad.

En las sombras virtuales, cada página tiene 128 × 128 texels de 32 bits, es decir, 64 KiB. Pasar de 4096 a 2048 páginas reduce cada capa de la reserva de 256 a 128 MiB. A cambio, si una escena necesita más páginas, las sombras pierden resolución. En este proyecto lo considero aceptable, porque los splats ya llevan las sombras de la captura en su color.

El trazado de rayos por hardware apenas aporta nada aquí: un splat no tiene triángulos con los que construir una estructura de aceleración.

He mantenido Lumen, las sombras virtuales y Substrate, porque la escena combina splats con mallas. Si la escena final no cabe en memoria o no alcanza los FPS previstos, los siguientes cambios serán desactivar Lumen (`r.DynamicGlobalIlluminationMethod=0`), pasar los reflejos a espacio de pantalla (`r.ReflectionMethod=2`) y, sin Lumen, dejar de generar campos de distancia (`r.GenerateMeshDistanceFields=False`).

No he medido por separado el ahorro de cada ajuste. La comparación se hará con la escena final:

| Configuración | FPS medios | Tiempo de fotograma (ms) | VRAM (MB) |
|---|---|---|---|
| Valores iniciales | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` |
| Valores optimizados | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` |
| Optimizados y `r.Gaussians.MaxSplats` ajustado | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` |

## 4. Clases propias

### 4.1 `AHotspotActor`

Representa un punto de interés. Guarda un título, una descripción, una imagen, un sonido opcional y una categoría (`EHotspotType`: Historia, Arquitectura o Detalle técnico).

Su raíz es una esfera de 150 cm de radio con el perfil de colisión `Trigger`. Genera eventos cuando el jugador entra o sale, pero no le bloquea el paso. El actor no usa `Tick`, así que no consume tiempo de CPU mientras nadie interactúa con él.

`GetTypeColor` devuelve un color para cada categoría. Lo usan el HUD y la propia esfera, de modo que los tipos se distinguen a simple vista en el juego y en el editor. `PlayAudio` y `StopAudio` controlan un `UAudioComponent` que no se activa solo. Si el hotspot no tiene sonido, `PlayAudio` no hace nada.

### 4.2 `UTfgMetricsLibrary`

Es una `UBlueprintFunctionLibrary`: todas sus funciones son estáticas y se pueden llamar desde cualquier Blueprint.

**FPS y tiempo de fotograma.** `GetCurrentFPS` y `GetFrameTimeMs` leen las medias que calcula el motor y que muestra `stat fps`. Es una media exponencial, en la que cada fotograma nuevo pesa un 25 %:

```text
ms(n) = 0,75 · ms(n-1) + 0,25 · ms del último fotograma
FPS = 1000 / ms(n)
```

Equivale aproximadamente a la media de los últimos 10 fotogramas. Como es una ventana corta, tomo varias muestras en cada punto de medida.

**VRAM.** `GetUsedVRAM` consulta `IDXGIAdapter3::QueryVideoMemoryInfo` para el segmento de memoria local y devuelve `CurrentUsage` en MB. Es la memoria dedicada que usa este proceso, sin contar otros programas. El portátil tiene dos GPU, así que la función busca el adaptador cuyos identificadores de fabricante y dispositivo coinciden con los de la GPU que usa Unreal. Lo busca una sola vez y lo conserva.

**Número de gaussianas.** `GetGaussianCount` recorre los `UGaussianSplatComponent` del mundo actual que están registrados y tienen un asset, y suma su `SplatCount`. Cuenta las gaussianas cargadas en la escena, no las visibles en cada fotograma. Si un mismo asset aparece dos veces, cuenta dos veces.

**Registro de mediciones.** `ExportBenchmarkSnapshotToCSV` añade una fila a `Saved/Benchmarks/benchmark.csv` con la fecha y hora, el mapa, los FPS, el tiempo de fotograma, la VRAM y el número de gaussianas. Si no puede escribir el archivo, devuelve `false` y la interfaz lo avisa.

**Colisiones.** `ToggleProxyCollisionVisibility` muestra u oculta todos los actores con el tag `ProxyCollision`, sin modificar su colisión.

He comprobado estas funciones con casos de resultado conocido:

| Prueba | Resultado |
|---|---|
| VRAM frente al contador de rendimiento de Windows | 188 MB frente a 191 MB |
| Escena sin splats | 0 gaussianas |
| Un splat de 1 234 gaussianas, y dos copias | 1 234 y 2 468 |
| Borrar una de las dos copias | 1 234 |
| Exportar con el CSV bloqueado por otro programa | Devuelve `false` y conserva las filas anteriores |

### 4.3 `AProxyCollisionActor`

Un splat es un conjunto de gaussianas sin superficie, así que el motor no tiene con qué calcular colisiones. La solución es colocar geometría sencilla e invisible sobre los suelos y las fachadas.

`AProxyCollisionActor` contiene una sola malla estática, por defecto un cubo de 1 m, con el perfil `BlockAll`. He elegido una malla en vez de un `UBoxComponent` por dos motivos: se puede cambiar por otra forma con colisión simple, y se puede dibujar rellena, mientras que la caja solo muestra sus aristas.

El constructor deja preparado todo lo necesario:

- Añade el tag `ProxyCollision`, con el que lo encuentra `UTfgMetricsLibrary`.
- Oculta el actor en juego. Esto no desactiva su colisión, y en el editor sigue visible para poder colocarlo.
- Excluye la malla de las sombras y de la iluminación indirecta, para que mostrarla no altere la escena.

Al mostrarlo se usa un material translúcido sin iluminación, con el color y la opacidad de `DebugColor`. Este material se compone después de la profundidad de campo. Como los splats sin reiluminación se dibujan antes del posprocesado, la caja se ve por delante de ellos.

Para validarlo he creado el nivel `Lvl_Pruebas`. Su suelo y su fachada visibles no tienen colisión, igual que un splat, y encima hay dos proxies ocultos. El personaje se mantiene sobre el suelo, y al alternar la visibilidad las cajas aparecen también por delante de un splat de prueba.

### 4.4 `ATfgPlayerController` y `ATfgHUD`

`ATfgPlayerController` atiende las teclas. Con `E` lanza un rayo desde la cámara, de 10 m por defecto. La esfera de un hotspot no bloquea ningún canal, así que el rayo busca por tipo de objeto y se detiene en la primera superficie que tape la vista. Si atraviesa varias esferas, elige el hotspot más centrado en la mira.

Con `V` cambia el personaje por `ATfgFreeCamera`, una cámara sin gravedad ni colisiones. El personaje queda oculto en su sitio y se recupera al volver. Con `1`, `2` y `3` lleva al jugador, o a la cámara libre, a 3 m del hotspot de cada categoría. A pie, antes de moverlo, comprueba que la cápsula del personaje cabe en el destino y que hay suelo. Prueba ocho posiciones alrededor del hotspot y prefiere la primera desde la que se ve. `H` oculta el HUD para hacer capturas limpias.

`ATfgHUD` dibuja sobre `UCanvas` las métricas, la ayuda de teclas, un marcador por hotspot y el panel del que esté abierto. El borde del panel lleva el color de la categoría y, si el hotspot tiene una imagen, aparece junto al texto con sus proporciones originales. Un aviso de 2 segundos confirma los cambios de cámara, los saltos, `Tab` y `F9`. Las métricas se actualizan cuatro veces por segundo para que se puedan leer. Todas las medidas se escalan con el alto de la pantalla.

Lo he probado en `Lvl_FirstPerson` simulando las pulsaciones: `E` abre el hotspot al que se apunta y lo cierra al repetirla, `Tab` muestra y oculta las dos cajas, `F9` añade una fila al CSV, `1`, `2` y `3` llevan a cada hotspot, `V` cambia de cámara y `H` oculta el HUD. El movimiento de la plantilla sigue funcionando al volver a primera persona.

## 5. Resultados finales

| Dato | Valor |
|---|---|
| Fotos capturadas, descartadas y válidas | `[PENDIENTE CAPTURA PITIEGUA]` |
| Tiempo de COLMAP | `[PENDIENTE CAPTURA PITIEGUA]` |
| Tiempo de entrenamiento | `[PENDIENTE CAPTURA PITIEGUA]` |
| Gaussianas y tamaño del `.ply` | `[PENDIENTE CAPTURA PITIEGUA]` |
| FPS medios y tiempo de fotograma | `[PENDIENTE CAPTURA PITIEGUA]` |
| VRAM utilizada | `[PENDIENTE CAPTURA PITIEGUA]` |
