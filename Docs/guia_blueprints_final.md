# Guía de uso en Play: `E`, `Tab` y `F9`

El HUD y las tres teclas están hechos en C++ (`ATfgHUD` y `ATfgPlayerController`). No hay que crear widgets ni conectar nodos.

Sustituye a los apartados 1, 2 y 3 de `checklist_ui_ue5.md`. No montes además esos nodos: cada tecla actuaría dos veces.

## 1. Escena de prueba

1. Abre `Lvl_FirstPerson`.
2. **Tools > Execute Python Script…** y elige `Tools/setup_test_scene.py`.
3. Guarda con `Ctrl+S` y dale a **Play**.

Coloca 3 hotspots y 2 colisiones proxy delante del PlayerStart, en la carpeta `TFG_Prueba` del Outliner. Si lo ejecutas otra vez:

- Sustituye los que creó él. Los textos vuelven a ser los del script, así que cámbialos en `Tools/setup_test_scene.py`. La imagen que hayas puesto se conserva.
- Borra los hotspots vacíos del nivel: los que no tienen título, descripción, imagen ni sonido.

Para que el panel muestre una foto, impórtala en Unreal y asígnala en **Image** del hotspot. Sale a la derecha del texto, sin deformarse.

## 2. Teclas

| Tecla | Qué hace |
|---|---|
| `E` | Abre el hotspot al que apuntas, hasta 10 m. Otra vez `E`, o `E` sin apuntar a ninguno, lo cierra |
| `Tab` | Muestra u oculta las cajas de colisión y avisa de cómo han quedado |
| `F9` | Añade una fila a `Saved/Benchmarks/benchmark.csv` y lo confirma. Si el CSV está abierto en Excel, avisa en rojo |

El alcance de `E` es **Interaction Distance**, en `BP_FirstPersonPlayerController`.

El borde del panel indica la categoría: ámbar para Historia, azul para Arquitectura y verde para Detalle técnico.

## 3. Medir con `F9`

Columnas: `fecha_hora, mapa, fps_medios, frame_ms, vram_usada_mb, n_gaussianas`

Para que los datos sirvan en la memoria:

- Mide en **Play > Standalone Game**. En el visor, la VRAM y los FPS incluyen el editor.
- Mide con las cajas ocultas (`Tab`), porque también cuestan tiempo de GPU. El HUD se oculta con el comando de consola `ShowHUD`.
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
