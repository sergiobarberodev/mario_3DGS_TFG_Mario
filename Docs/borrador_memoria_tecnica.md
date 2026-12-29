# Borrador de la memoria técnica

He marcado con `[PENDIENTE CAPTURA PITIEGUA]` los datos que dependen de la captura final y los reúno en el apartado 5. Las demás cifras salen del código del proyecto, del código del motor o de pruebas que ya he hecho.

## 1. Arquitectura del proyecto

Desarrollé la aplicación en Unreal Engine 5.7.4 a partir de la plantilla First Person. De ella conservo el personaje, el movimiento y Enhanced Input. Sobre esa base añadí dos piezas: un módulo propio de C++, `TFG_3DGS_MarioBG`, y el plugin StarLightGS, que importa y dibuja los splats.

### 1.1 Reparto entre C++ y Blueprints

Implementé en C++ lo que necesita acceder al motor o debe comportarse igual en todos los niveles. Dejé en Blueprints lo que ya resolvía la plantilla.

| Elemento | Dónde está | Motivo |
|---|---|---|
| Datos y audio de los hotspots | C++ (`AHotspotActor`) | Todos los hotspots comparten la misma estructura |
| Colisión de los splats | C++ (`AProxyCollisionActor`) | La configuración correcta viene puesta y no depende de cada nivel |
| Métricas, CSV y perfiles de calidad | C++ (`UTfgMetricsLibrary`) | Blueprint no tiene acceso a DXGI ni a los datos del plugin |
| Teclas, saltos, menú y tour | C++ (`ATfgPlayerController`) | Funcionan en cualquier nivel sin conectar nodos |
| HUD, panel de información y menú | C++ (`ATfgHUD`) | No necesita widgets |
| Cámara libre | C++ (`ATfgFreeCamera`) | Permite enseñar el splat desde ángulos imposibles a pie |
| Personaje, movimiento y modo de juego | Blueprints de la plantilla | Ya funcionaban |

Uní las dos partes por herencia: `BP_FirstPersonPlayerController` hereda de `ATfgPlayerController` y mantiene el movimiento de la plantilla, y `BP_FirstPersonGameMode` usa `ATfgHUD` como HUD. Además, declaré `AHotspotActor::OnInteract` como `BlueprintImplementableEvent`, para poder diseñar otra ventana en un Blueprint hijo sin tocar el C++.

### 1.2 Organización del repositorio

| Carpeta | Contenido |
|---|---|
| `Source/TFG_3DGS_MarioBG/` | Módulo de C++ |
| `Plugins/StarLightGS/` | Código del plugin |
| `Content/_TFG/` | Contenido propio, separado del de la plantilla |
| `Config/` | Ajustes del motor y del empaquetado |
| `Tools/` | Scripts de Python |
| `Docs/` | Guías, registros de pruebas y este borrador |

Excluí de Git los splats (`.ply`, `.spz`, `.sog` y `Content/_TFG/Splats/`) por su tamaño, y también los binarios. Quien clone el repositorio tiene que compilar el proyecto y copiar los splats aparte.

En `Tools/` escribí dos scripts:

- `prep_images.py` prepara la captura para COLMAP. Extrae fotogramas de los vídeos, reduce las imágenes a 1800 px de lado máximo y aparta las borrosas, las subexpuestas y las sobreexpuestas. No modifica los originales.
- `setup_test_scene.py` monta desde el editor una escena de prueba con tres hotspots y dos colisiones. Si lo repito, conserva las imágenes y los sonidos que ya había asignado.

### 1.3 Integración de StarLightGS

StarLightGS es un plugin de código abierto de CoSTAR National Lab, con licencia MIT. Requiere Unreal Engine 5.7 o posterior y su descriptor lo marca como versión beta. Lo incluí como plugin de proyecto, con su código fuente, para compilarlo junto al resto y fijar la versión en el repositorio.

| Módulo | Tipo | Función |
|---|---|---|
| `GaussiansRenderer` | Runtime, carga en `PostConfigInit` | Shaders, ordenación en GPU y dibujado |
| `Gaussians` | Runtime | Asset (`UGSplatAsset`), componente (`UGaussianSplatComponent`) y volúmenes de recorte |
| `GaussiansEditor` | Editor | Importación y exportación de `.ply` |

**Importación.** El plugin lee la posición, la rotación, la escala, la opacidad y el color de cada gaussiana. Por defecto multiplica el tamaño por 100, para pasar de metros a centímetros, y cambia los ejes al sistema de Unreal. Encontré dos limitaciones que afectan a este trabajo:

- Todavía no admite los armónicos esféricos de orden superior. El color de cada gaussiana es constante y no cambia con el punto de vista, así que pierdo los reflejos que recoge el entrenamiento.
- La reiluminación necesita una normal por gaussiana, además de la metalicidad y la rugosidad. Un `.ply` de entrenamiento estándar no las incluye, por lo que la escena conserva la luz que había durante la captura.

**Dibujado.** El plugin se engancha al renderizador con una `FSceneViewExtension`. En cada fotograma proyecta a pantalla las gaussianas visibles, las ordena por profundidad con un radix sort en GPU y las mezcla. Los splats sin reiluminación se dibujan justo antes del posprocesado y comparan su profundidad con la de las mallas, de modo que una malla opaca tapa correctamente a un splat.

**Dependencias.** Configuré así `TFG_3DGS_MarioBG.Build.cs`:

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
PrivateDependencyModuleNames.AddRange(new string[] { "InputCore", "RHI", "GameplayTags", "Gaussians", "GaussiansRenderer" });

if (Target.Platform == UnrealTargetPlatform.Win64)
{
	PublicSystemLibraries.Add("dxgi.lib");
}
```

- `Gaussians` y `GaussiansRenderer` dan acceso al componente de los splats, que uso para contar gaussianas.
- `GameplayTags` es necesario porque la cabecera pública de ese componente usa `FGameplayTagContainer`.
- `InputCore` define las teclas, `RHI` identifica la GPU en uso y `dxgi.lib` permite consultar la VRAM.

Las dependencias del plugin son privadas, porque ninguna cabecera pública de mi módulo expone sus tipos. A cambio, el módulo no compila si falta StarLightGS.

## 2. Controles

| Tecla | Función | Clase C++ responsable |
|---|---|---|
| `W` `A` `S` `D`, `Espacio`, ratón | Andar, saltar y mirar | Plantilla (Blueprint y Enhanced Input) |
| `E` | Abrir o cerrar el hotspot al que apunto | `ATfgPlayerController` |
| `1`, `2`, `3` | Ir al hotspot de Historia, Arquitectura o Detalle técnico | `ATfgPlayerController` |
| `T` | Iniciar o cancelar el tour automático | `ATfgPlayerController` |
| `Mayús` + `T` | Iniciar el tour en bucle | `ATfgPlayerController` |
| `V` | Alternar entre primera persona y cámara libre | `ATfgPlayerController` y `ATfgFreeCamera` |
| `W` `A` `S` `D`, `Espacio`, `C`, `Mayús` | En cámara libre: volar, subir, bajar e ir más rápido | `ATfgFreeCamera` |
| `Q` | Cambiar el perfil de calidad: Bajo, Medio o Alto | `ATfgPlayerController` y `UTfgMetricsLibrary` |
| `Tab` | Mostrar u ocultar las colisiones | `ATfgPlayerController` y `UTfgMetricsLibrary` |
| `F9` | Guardar una medición en el CSV | `ATfgPlayerController` y `UTfgMetricsLibrary` |
| `H` | Ocultar o mostrar el HUD | `ATfgPlayerController` y `ATfgHUD` |
| `Esc` o `P` | Abrir o cerrar el menú de pausa | `ATfgPlayerController` y `ATfgHUD` |

Dentro del editor, `Esc` detiene la partida antes de llegar al juego. Por eso añadí `P` como alternativa.

## 3. Clases propias

### 3.1 `AHotspotActor`

Representa un punto de interés. Guarda un título, una descripción, una imagen, un sonido opcional y una categoría (`EHotspotType`: Historia, Arquitectura o Detalle técnico).

Usé como raíz una esfera de 150 cm de radio con el perfil de colisión `Trigger`, que no bloquea el paso. Desactivé su `Tick`, así que no consume tiempo de CPU mientras nadie interactúa con él.

`GetTypeColor` devuelve el color de cada categoría. Lo aplico al HUD y a la esfera, para distinguir los tipos a simple vista. `PlayAudio` y `StopAudio` controlan un `UAudioComponent`: la locución empieza al abrir el hotspot y se detiene al cerrarlo o al abrir otro.

### 3.2 `AProxyCollisionActor`

Un splat es un conjunto de gaussianas sin superficie, así que el motor no tiene con qué calcular colisiones. Lo resolví con geometría sencilla e invisible que coloco sobre los suelos y las fachadas.

Cada actor contiene una malla estática, por defecto un cubo de 1 m, con el perfil `BlockAll`. Elegí una malla en vez de un `UBoxComponent` por dos motivos: puedo cambiarla por otra forma con colisión simple y puedo dibujarla rellena, mientras que la caja solo muestra sus aristas.

En el constructor dejé preparado lo necesario:

- Añadí el tag `ProxyCollision`, con el que lo encuentra `UTfgMetricsLibrary`.
- Oculté el actor en juego. Su colisión sigue activa y en el editor continúa visible para colocarlo.
- Excluí la malla de las sombras y de la iluminación indirecta, para que mostrarla no altere la escena.

Para validarlo creé el nivel `Lvl_Pruebas`. Su suelo y su fachada visibles no tienen colisión, igual que un splat, y encima puse dos proxies ocultos. El personaje se mantiene sobre el suelo, y al pulsar `Tab` las cajas aparecen también por delante de un splat de prueba.

### 3.3 `UTfgMetricsLibrary`

Es una `UBlueprintFunctionLibrary`: todas sus funciones son estáticas y puedo llamarlas desde C++ o desde cualquier Blueprint.

**FPS y tiempo de fotograma.** `GetCurrentFPS` y `GetFrameTimeMs` leen la media exponencial del motor, la misma que muestra `stat fps`:

```text
ms(n) = 0,75 · ms(n-1) + 0,25 · ms del último fotograma
FPS = 1000 / ms(n)
```

Equivale aproximadamente a la media de los últimos 10 fotogramas. Como es una ventana corta, tomo varias muestras en cada punto de medida.

**VRAM.** `GetUsedVRAM` consulta `IDXGIAdapter3::QueryVideoMemoryInfo` y devuelve la memoria dedicada que usa este proceso, sin contar otros programas. El portátil tiene dos GPU, así que busco el adaptador cuyos identificadores coinciden con los de la GPU que usa Unreal.

**Número de gaussianas.** `GetGaussianCount` suma el `SplatCount` de los componentes de StarLightGS registrados en el mundo. Cuenta las gaussianas cargadas, no las visibles en cada fotograma.

**Registro de mediciones.** `ExportBenchmarkSnapshotToCSV` añade una fila a `Saved/Benchmarks/benchmark.csv` con la fecha y hora, el mapa, los FPS, el tiempo de fotograma, la VRAM, el número de gaussianas y el perfil de calidad (`QualityPreset`). Si el archivo es anterior a esa última columna, la añade sin perder las filas que ya tenía. Si no puede escribir, devuelve `false` y el HUD lo avisa.

**Perfiles de calidad.** `SetQualityPreset` cambia la escalabilidad en ejecución con `UGameUserSettings`. El apartado 4.3 describe los tres perfiles.

**Colisiones.** `ToggleProxyCollisionVisibility` muestra u oculta los actores con el tag `ProxyCollision`, sin modificar su colisión.

Comprobé estas funciones con casos de resultado conocido:

| Prueba | Resultado |
|---|---|
| VRAM frente al contador de rendimiento de Windows | 188 MB frente a 191 MB |
| Escena sin splats | 0 gaussianas |
| Un splat de 1 234 gaussianas, y dos copias | 1 234 y 2 468 |
| Borrar una de las dos copias | 1 234 |
| Exportar con el CSV bloqueado por otro programa | Devuelve `false` y conserva las filas anteriores |
| Exportar sobre un CSV sin la columna `QualityPreset` | Añade la columna y conserva las filas anteriores |

### 3.4 `ATfgPlayerController`

Atiende las teclas y coordina las demás clases.

**Interacción.** Con `E` lanzo un rayo desde la cámara, de 10 m por defecto. El rayo se detiene en la primera superficie que tape la vista. Si atraviesa varias esferas, elijo el hotspot más centrado en la mira.

**Saltos.** Con `1`, `2` y `3` llevo al jugador a 3 m del hotspot de cada categoría. A pie, compruebo antes que la cápsula del personaje cabe en el destino y que hay suelo. Pruebo ocho posiciones alrededor del hotspot y prefiero la primera desde la que se ve.

**Tour automático.** La cámara visita los tres hotspots en orden. Interpolo la posición con `FMath::VInterpTo` y el giro con `FMath::RInterpTo`. Hago que la velocidad de interpolación crezca durante el primer segundo y medio, para que el arranque sea suave, y limito el avance a 15 m/s. Al llegar abro el panel y espero 6 segundos, o lo que dure la locución si es más larga. `T`, el ratón o `W` `A` `S` `D` lo cancelan al instante. Al terminar, el personaje aparece bajo la cámara; si ahí no hay suelo, vuelve a donde estaba.

**Menú de pausa.** Guardo las opciones en una lista, cada una con su texto, su explicación y su acción, y `ATfgHUD` la dibuja por grupos en un panel a la izquierda, con la escena a la vista. La calidad se cambia ahí mismo con un selector que no cierra el menú, así se ve el efecto al momento. Puse sus teclas en un `UInputComponent` aparte que bloquea las demás mientras está abierto. La opción de exportar espera un segundo tras cerrar el menú, para medir la escena y no el propio menú.

### 3.5 `ATfgHUD`

Dibuja sobre `UCanvas` las métricas, la ayuda de teclas, un marcador por hotspot, el panel del que esté abierto y el menú de pausa. Una barra lateral en el panel lleva el color de la categoría y, si el hotspot tiene una imagen, aparece junto al texto con sus proporciones originales.

Añadí avisos de 2 segundos que confirman cada acción, en verde si ha ido bien y en rojo si ha fallado. Actualizo las métricas cuatro veces por segundo para que sean legibles y escalo todas las medidas con el alto de la pantalla.

### 3.6 `ATfgFreeCamera`

Es un `APawn` con una cámara, sin gravedad ni colisiones. Al activarla oculto al personaje, lo dejo en su sitio y lo recupero al volver. También es la cámara que mueve el tour: en ese caso desactivo su lectura del teclado y del ratón.

Probé los controles en `Lvl_FirstPerson` simulando las pulsaciones. Comprobé cada tecla, el tour completo y en bucle, las formas de cancelarlo y todas las opciones del menú.

## 4. Configuración, rendimiento y empaquetado

Trabajo con un portátil con una RTX 4060 Laptop de 8 GB (8 188 MiB). En esa memoria tienen que caber los splats, los buffers del plugin, los recursos de Unreal y, durante el desarrollo, el propio editor.

### 4.1 Ajustes de `Config/DefaultEngine.ini`

| Variable | Antes | Ahora | Efecto |
|---|---|---|---|
| `r.RayTracing` | True | False | No crea estructuras de aceleración ni shaders de trazado de rayos |
| `r.RayTracing.RayTracingProxies.ProjectEnabled` | True | False | No genera mallas auxiliares para el trazado de rayos |
| `r.TSR.History.ScreenPercentage` | 200 en calidad Épica | 100 | El historial de TSR tiene cuatro veces menos píxeles |
| `r.Shadow.Virtual.MaxPhysicalPages` | 4096 en calidad Épica | 2048 | Reduce a la mitad la reserva de sombras virtuales |
| `r.Streaming.LimitPoolSizeToVRAM` | 0 en calidad Épica | 1 | El almacén de texturas no supera la VRAM disponible |

La escalabilidad del motor controla normalmente los tres últimos valores. Al fijarlos en el proyecto tienen más prioridad y no cambian con el perfil de calidad.

En las sombras virtuales, cada página ocupa 64 KiB (128 × 128 texels de 32 bits). Al pasar de 4096 a 2048 páginas, cada capa de la reserva baja de 256 a 128 MiB. Si una escena necesita más páginas, las sombras pierden resolución. Lo considero aceptable porque los splats ya llevan en su color las sombras de la captura.

Desactivé el trazado de rayos por hardware porque apenas aporta nada aquí: un splat no tiene triángulos con los que construir una estructura de aceleración. Mantuve Lumen, las sombras virtuales y Substrate, porque la escena combina splats con mallas. Si la escena final no cabe en memoria, desactivaré primero Lumen (`r.DynamicGlobalIlluminationMethod=0`) y después pasaré los reflejos a espacio de pantalla (`r.ReflectionMethod=2`).

### 4.2 Memoria de StarLightGS

A partir del código del plugin calculé dos costes en la GPU:

- **Datos de la escena.** Cada gaussiana sin reiluminación ocupa 56 bytes: 12 de posición, 12 de escala, 16 de rotación y 16 de color y opacidad. Un millón ocupa unos 53 MiB.
- **Buffers de trabajo.** Suman 68 bytes por gaussiana, pero su tamaño depende de la variable `r.Gaussians.MaxSplats` y no de las gaussianas de la escena. Con su valor por defecto, 5 000 000, son unos 324 MiB aunque la escena sea pequeña.

Lo comprobé con un splat sintético de 7 381 gaussianas, a 1280 × 720:

| `r.Gaussians.MaxSplats` | VRAM del proceso | Imagen |
|---|---|---|
| 5 000 000 (por defecto) | 2 052 MB | Referencia |
| 1 000 000 | 1 797 MB | Igual que la referencia |
| 100 000 | 1 798 MB | Faltaba una franja de gaussianas en un borde |

Con 1 000 000 libero 255 MB y la imagen no cambia. Son menos que los 324 MiB calculados, algo esperable porque Unreal reutiliza la memoria temporal entre pases. Con 100 000 no libero más memoria.

La franja que faltaba con 100 000 no se debía a ese límite. También faltaban gaussianas con el valor por defecto, tanto en el editor como en el `.exe`, en líneas muy finas que cambiaban de sitio en cada ejecución. Para estudiarlo generé una pared plana de 121 × 61 gaussianas y escribí un script que mira en la captura el brillo de cada una. Encontré dos errores en los shaders del plugin.

**Hilos sobrantes en `GSplatCulling.usf`.** Este shader apunta en una lista las gaussianas visibles y trabaja en grupos de 128 hilos. Para 7 381 gaussianas lanza 58 grupos, es decir, 7 424 hilos, y los 43 que sobran también se marcaban como visibles. La lista solo tiene 7 381 huecos, así que cada hilo sobrante que se adelantaba dejaba fuera a una gaussiana real. Esos accesos fuera de la lista devolvían un 0, así que además la primera gaussiana se dibujaba repetida. El orden de los hilos lo decide la GPU y la lista se calcula una sola vez, al cargar el splat; por eso los huecos no se movían durante una ejecución, pero cambiaban en la siguiente. Lo corregí exigiendo que el índice sea menor que el número de gaussianas.

El alcance era pequeño: en un splat de hasta 8 millones se perdían como mucho 127 gaussianas, y ninguna si el total es múltiplo de 128. Lo confirmé con otra pared de 7 424 gaussianas, que no tenía estos huecos.

**Elipses a 45° en `GSCompute.usf`.** Cada gaussiana se proyecta como una elipse y el shader calcula la dirección de su eje mayor sumando dos vectores. Si la elipse está inclinada exactamente 45° en uno de los dos sentidos, esos vectores se anulan y la gaussiana desaparece. Lo mismo ocurre si se proyecta como un círculo perfecto. En la pared faltaba por eso una diagonal de 61 gaussianas, siempre la misma. En una captura real es muy raro que se dé esa igualdad exacta. Lo corregí usando solo el vector que no puede anularse.

| Pared de 7 381 gaussianas | Líneas verticales | Diagonal |
|---|---|---|
| Plugin original | Faltan 32 o 43 | Faltan 61 |
| Solo con la primera corrección | 0 | Faltan 61 |
| Con las dos correcciones | 0 | 0 |

Repetí la prueba final en 16 ejecuciones, con `r.Gaussians.MaxSplats` en 100 000, 1 000 000 y 5 000 000 y con la resolución interna al 50, 71 y 100 %, y no faltó ninguna gaussiana. Una nube de 3 000 gaussianas alargadas y giradas al azar se ve igual antes y después. El rendimiento tampoco cambia: medí por parejas, con el shader original y el corregido, y obtuve 110 y 109 FPS, y después 94 y 94, con un millón de gaussianas; con la pared fueron 231 en los dos casos. Hice estas pruebas con la versión de editor (`-game`) y me falta repetirlas en el `.exe`.

### 4.3 Perfiles de calidad

| Perfil | Nivel de Unreal | Resolución interna |
|---|---|---|
| Bajo | Low | 50 % |
| Medio | Medium | 71 % |
| Alto | Epic | 100 % |

La aplicación arranca siempre en Alto, para que las mediciones partan de la misma configuración. Si algún ajuste no coincide con ninguno de los tres, el CSV indica `Personalizado`. Dentro del editor restauro la calidad original al terminar la partida, porque la escalabilidad es global y afectaría también al visor.

En una prueba preliminar en `Lvl_FirstPerson`, sin splats y a 1280 × 720, obtuve unos 118 FPS en Alto, 164 en Medio y 221 en Bajo. No comparo todavía la VRAM entre perfiles, porque al cambiar en caliente depende de los recursos que ya estaban cargados. Para la comparación final reiniciaré la aplicación antes de medir cada perfil.

### 4.4 Empaquetado para Windows

Empaquetar la aplicación sacó a la luz tres problemas que no aparecían en el editor.

**Shaders de DirectX 11.** El primer intento falló. El proyecto pedía shaders para DirectX 11 (`PCD3D_SM5`), y ese compilador rechaza `GSCompute.usf`, uno de los shaders de StarLightGS. Lo resolví quitando ese formato de `DefaultEngine.ini`. La aplicación ya usaba DirectX 12 y Shader Model 6, así que no pierdo nada en mi equipo, pero el `.exe` necesita una GPU compatible con ambos.

**Mapas que faltaban.** Unreal solo incluía el mapa por defecto. Activé `bCookAll` y `bCookMapsOnly` en `DefaultGame.ini` para que incluya todos los mapas del proyecto, con los splats que usan.

**Cierre al cargar un splat.** Una versión empaquetada prepara los componentes de la escena en varios hilos a la vez, mientras el hilo principal espera. `UGSplatAsset::GetOrCreateResource`, de StarLightGS, solo admitía el hilo principal y cerraba la aplicación. La modifiqué para que acepte también esos hilos y la protegí con un cerrojo, por si dos componentes piden el mismo splat a la vez. Además, corregí la creación de los recursos de la GPU, que en esos hilos usaba una lista de órdenes reservada al hilo de renderizado. Junto con las dos correcciones de shaders del apartado 4.2, son los únicos cambios que hice en el código del plugin.

Con las tres correcciones empaqueté una copia del proyecto con un splat sintético de 7 381 gaussianas. Abrí varias veces las versiones Development y Shipping: el splat carga, el HUD cuenta todas las gaussianas y las teclas, el menú, el tour, los perfiles y el CSV funcionan. La primera vez que abro el `.exe`, Unreal compila los shaders para la tarjeta gráfica, y por eso tarda más en cerrarse.

## 5. Pendiente de la captura

**Captura y entrenamiento**

- Fotos capturadas, descartadas y válidas: `[PENDIENTE CAPTURA PITIEGUA]`
- Tiempo de COLMAP: `[PENDIENTE CAPTURA PITIEGUA]`
- Tiempo e iteraciones de entrenamiento: `[PENDIENTE CAPTURA PITIEGUA]`
- Número de gaussianas y tamaño del `.ply` final: `[PENDIENTE CAPTURA PITIEGUA]`
- Valor elegido de `r.Gaussians.MaxSplats`: `[PENDIENTE CAPTURA PITIEGUA]`

**Rendimiento por perfil, con la escena final**

| Perfil | FPS medios | Tiempo de fotograma (ms) | VRAM (MB) |
|---|---|---|---|
| Bajo | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` |
| Medio | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` |
| Alto | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` |

**Efecto de la optimización, en perfil Alto**

| Configuración | FPS medios | Tiempo de fotograma (ms) | VRAM (MB) |
|---|---|---|---|
| Valores iniciales | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` |
| Valores optimizados | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` |
| Optimizados y `r.Gaussians.MaxSplats` ajustado | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` | `[PENDIENTE CAPTURA PITIEGUA]` |

**Contenido e imágenes**

- Comprobación en el `.exe` final de que ya no faltan gaussianas (corregido en el apartado 4.2): `[PENDIENTE CAPTURA PITIEGUA]`
- Fotografías reales en los paneles de los hotspots: `[PENDIENTE CAPTURA PITIEGUA]`
- Capturas de la aplicación con el splat de Pitiegua: `[PENDIENTE CAPTURA PITIEGUA]`
