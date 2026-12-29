# Guía de uso en Play

El HUD y las teclas están hechos en C++ (`ATfgHUD` y `ATfgPlayerController`). No hay que crear widgets ni conectar nodos.

Sustituye a los apartados 1, 2 y 3 de `checklist_ui_ue5.md`. No montes además esos nodos: cada tecla actuaría dos veces.

## 1. Escena de prueba

1. Abre `Lvl_FirstPerson`.
2. **Tools > Execute Python Script…** y elige `Tools/setup_test_scene.py`.
3. Guarda con `Ctrl+S` y dale a **Play**.

Coloca 3 hotspots y 2 colisiones proxy delante del PlayerStart, en la carpeta `TFG_Prueba` del Outliner. Si lo ejecutas otra vez:

- Sustituye los que creó él. Los textos vuelven a ser los del script, así que cámbialos en `Tools/setup_test_scene.py`. La imagen y el sonido que hayas puesto se conservan.
- Borra los hotspots vacíos del nivel: los que no tienen título, descripción, imagen ni sonido.

Para que el panel muestre una foto, impórtala en Unreal y asígnala en **Image** del hotspot. Sale a la derecha del texto, sin deformarse.

Para que suene una locución, importa un `.wav` y asígnalo en **Sound**. Empieza al abrir el hotspot con `E` y se detiene al cerrarlo, al abrir otro o al saltar a otro con `1`-`3`. En el menú de pausa también se pausa.

## 2. Teclas

| Tecla | Qué hace |
|---|---|
| `E` | Abre el hotspot al que apuntas, hasta 10 m. Otra vez `E`, o `E` sin apuntar a ninguno, lo cierra |
| `1`, `2`, `3` | Te lleva frente al hotspot de Historia, Arquitectura o Detalle técnico, mirando hacia él |
| `T` | Inicia el tour automático por los tres hotspots. Otra vez `T` lo cancela |
| `Mayús` + `T` | Inicia el tour en bucle |
| `V` | Alterna entre primera persona y cámara libre |
| `Q` | Cambia el perfil de calidad: Bajo, Medio o Alto |
| `H` | Oculta o muestra todo el HUD, para hacer capturas limpias |
| `Esc` o `P` | Abre y cierra el menú de pausa |
| `Tab` | Muestra u oculta las cajas de colisión y avisa de cómo han quedado |
| `F9` | Añade una fila a `Saved/Benchmarks/benchmark.csv` y lo confirma. Si el CSV está abierto en Excel, avisa en rojo |

En el menú se elige con las flechas e `Intro`, o con el ratón. Mientras está abierto, las demás teclas no hacen nada. La **Calidad** se cambia con las flechas izquierda y derecha, con `Intro` o con un clic en Bajo, Medio o Alto, y el menú sigue abierto. **Exportar medición** espera un segundo tras cerrarse, para medir la escena y no el menú.

Dentro del editor, `Esc` detiene el Play antes de que la tecla llegue al juego: usa `P`. En **Standalone Game** y en el `.exe` funcionan las dos.

En cámara libre: `WASD` vuela hacia donde miras, `Espacio` sube, `C` baja y `Mayús` triplica la velocidad. Atraviesa paredes y suelo. Al volver a primera persona sigues donde dejaste al personaje.

El tour se detiene 6 segundos en cada hotspot, o lo que dure su sonido si es más largo. También se cancela al mover el ratón o pulsar `WASD`, y te deja donde estaba la cámara. Si ahí no hay suelo, vuelves a donde lo iniciaste. Vuela en línea recta: si atraviesa una pared, gira los hotspots para cambiar los puntos de parada.

El juego arranca siempre en calidad Alta (nivel Epic de Unreal).

Con `1`, `2` y `3` te colocas a 3 m del hotspot, mirando en el sentido de su flecha roja (eje X). Gíralo en el editor para elegir el punto de vista. Si ese lado no sirve, se prueba otro. A pie hace falta suelo con colisión; en cámara libre no. Si hay varios hotspots de la misma categoría, va solo a uno de ellos.

El alcance de `E` (**Interaction Distance**), la distancia de `1`-`3` (**View Distance**) y la espera del tour (**Tour Stop Seconds**) están en `BP_FirstPersonPlayerController`.

El borde del panel indica la categoría: ámbar para Historia, azul para Arquitectura y verde para Detalle técnico.

## 3. Medir con `F9`

Columnas: `fecha_hora, mapa, fps_medios, frame_ms, vram_usada_mb, n_gaussianas, QualityPreset`

Si el CSV es anterior a `QualityPreset`, la columna se añade sola y las filas viejas la dejan vacía.

Para que los datos sirvan en la memoria:

- Mide en **Play > Standalone Game**. En el visor, la VRAM y los FPS incluyen el editor.
- Mide con las cajas ocultas (`Tab`), porque también cuestan tiempo de GPU. Oculta también el HUD con `H`; `F9` sigue guardando, aunque no verás el aviso.
- Para comparar perfiles, reinicia el juego antes de medir cada uno. Si cambias con `Q` en caliente, la VRAM incluye recursos del perfil anterior.
- `fps_medios` es la media de unos 10 fotogramas. Quédate quieto y pulsa `F9` de 3 a 5 veces en cada punto, con 2 segundos entre pulsaciones.
- Unreal ya usa `F9` para hacer una captura de pantalla, así que cada fila tendrá su imagen en `Saved/Screenshots/`.
- `Saved/` no se sube a Git. Copia el CSV a `Docs/` cuando tengas los datos buenos.
- En Excel en español, ábrelo con **Datos > De texto/CSV**, para que separe bien las columnas y los decimales.

## 4. Opcional: una ventana propia para los hotspots

Solo si más adelante quieres un diseño distinto al del HUD. Pon antes **Interaction Distance** a 0, para que la `E` de C++ no abra también su panel.

Crea `BP_Hotspot`, hijo de `HotspotActor`, con un componente **Widget** llamado `HotspotWidget` (Space = **Screen**, Visible = desactivado). En su grafo:

```text
On Component Begin Overlap (InteractionSphere)
  → Branch (Other Actor == Get Player Pawn)
      True → Enable Input (Player Controller = Get Player Controller)

On Component End Overlap (InteractionSphere)
  → Branch (Other Actor == Get Player Pawn)
      True → Disable Input (Player Controller = Get Player Controller)
           → Set Visibility (Target = HotspotWidget, New Visibility = false)
           → Stop Audio

E (Pressed)
  → On Interact

Event On Interact
  → Toggle Visibility (Target = HotspotWidget)
  → Branch (Is Visible (Target = HotspotWidget))
      True  → Play Audio
      False → Stop Audio
```

## 5. Colisiones en el nivel de Pitiegua

Arrastra `ProxyCollisionActor` desde **Place Actors** y escálalo sobre el suelo y las fachadas. Con escala 1 mide 1 metro. `Debug Color` cambia su color.

En `Content/_TFG/Maps/Lvl_Pruebas` hay un ejemplo: el suelo y la fachada que se ven no tienen colisión, como un splat, y lo que te sostiene son dos proxies.

## 6. Empaquetar el `.exe`

1. En **Project Settings > Maps & Modes**, pon en **Game Default Map** el nivel con el que debe arrancar.
2. **Platforms > Windows > Package Project** y elige una carpeta fuera del proyecto. La primera vez tarda unos 10 minutos.
3. Abre `TFG_3DGS_MarioBG.exe`, dentro de la carpeta `Windows`. Para llevarlo a otro equipo, copia la carpeta entera.

Se incluyen todos los niveles de `Content`, con los splats que usan. Borra los que ya no necesites para que el paquete ocupe menos.

El equipo necesita una GPU con DirectX 12 y Shader Model 6. No vuelvas a activar **SM5** en los formatos de DirectX 11: StarLightGS no compila con él y el empaquetado falla.

La primera vez que lo abras irá a tirones y, al salir, el proceso puede seguir activo un par de minutos aunque la ventana ya se haya cerrado: está compilando shaders para tu tarjeta gráfica. Ábrelo una vez antes de medir o de enseñarlo.

Si actualizas StarLightGS, conserva los dos cambios marcados con `TFG:` en `Plugins/StarLightGS/Source/Gaussians/Private/GSplatAsset.cpp`. Sin ellos, el `.exe` se cierra al cargar un splat.

El CSV de `F9` queda en `Windows\TFG_3DGS_MarioBG\Saved\Benchmarks`. Si empaquetas en **Shipping**, queda en `%LOCALAPPDATA%\TFG_3DGS_MarioBG\Saved\Benchmarks`.
