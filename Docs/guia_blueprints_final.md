# Guía de Blueprints: `F9`, `Tab` y `E`

Sustituye a los apartados 1 y 3 de `checklist_ui_ue5.md`. El widget `WBP_Metrics` se crea como dice su apartado 2.

Las tres teclas están libres en la plantilla. En cada grafo, clic derecho y busca el nombre del nodo. Las teclas aparecen en **Input > Keyboard Events**.

## 1. `F9`: guardar una medición

En `BP_FirstPersonPlayerController`:

```text
F9 (Pressed)
  → Export Benchmark Snapshot To CSV
  → Branch (Condition = Return Value)
      True  → Print String (In String = File Path)
      False → Print String ("No se ha guardado. ¿Está abierto el CSV en Excel?")
```

Cada pulsación añade una fila a `Saved/Benchmarks/benchmark.csv`:

`fecha_hora, mapa, fps_medios, frame_ms, vram_usada_mb, n_gaussianas`

Para que los datos sirvan en la memoria:

- Mide en **Play > Standalone Game**. En el visor, la VRAM y los FPS incluyen el editor.
- Mide con las métricas y las cajas ocultas (`Tab`), porque también cuestan tiempo de GPU.
- `fps_medios` es la media de unos 10 fotogramas. Quédate quieto y pulsa `F9` de 3 a 5 veces en cada punto, con 2 segundos entre pulsaciones.
- Unreal ya usa `F9` para hacer una captura de pantalla, así que cada fila tendrá su imagen en `Saved/Screenshots/`.
- `Saved/` no se sube a Git. Copia el CSV a `Docs/` cuando tengas los datos buenos.
- En Excel en español, ábrelo con **Datos > De texto/CSV**, para que separe bien las columnas y los decimales.

## 2. `Tab`: métricas y cajas de colisión

En `BP_FirstPersonPlayerController`, al final del **Event BeginPlay** que ya existe:

```text
→ Create Widget (Class = WBP_Metrics, Owning Player = Self)
→ Promote to Variable (MetricsWidget)
→ Add to Viewport
→ Set Visibility (Target = MetricsWidget, In Visibility = Collapsed)
```

Y en el mismo grafo:

```text
Tab (Pressed)
  → Flip Flop
      A → Set Visibility (Target = MetricsWidget, Not Hit-Testable (Self & All Children))
      B → Set Visibility (Target = MetricsWidget, Collapsed)
  → (A y B) Toggle Proxy Collision Visibility
```

## 3. `E`: abrir un hotspot

Crea `BP_Hotspot`, hijo de `HotspotActor`. La esfera (`InteractionSphere`) y el audio (`AudioComponent`) ya vienen de C++. Añade solo un componente **Widget** llamado `HotspotWidget`:

- Widget Class = `WBP_Hotspot`
- Space = **Screen**
- Draw at Desired Size = activado
- Visible = desactivado

`WBP_Hotspot` lleva dos TextBlock (`Txt_Titulo` y `Txt_Descripcion`) y esta función:

```text
SetHotspotInfo (Titulo: Text, Descripcion: Text, Color: Linear Color)
  → Set Text (Txt_Titulo, Titulo)
  → Set Text (Txt_Descripcion, Descripcion)
  → Set Color and Opacity (Txt_Titulo, Make SlateColor (Specified Color = Color))
```

En `BP_Hotspot`:

```text
Event BeginPlay
  → Get User Widget Object (Target = HotspotWidget)
  → Cast To WBP_Hotspot
  → SetHotspotInfo (Title, Description, Get Type Color)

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

En cada hotspot del nivel rellena **Title**, **Description**, **Hotspot Type** y, si quieres, **Sound**.

Para mostrar solo un tipo: **Get All Actors Of Class** (`BP_Hotspot`) → **For Each Loop** → **Set Actor Enable Collision** (New Actor Enable Collision = `Hotspot Type` == el tipo elegido). Los demás dejan de responder a `E`.

## 4. Prueba en `Lvl_Pruebas`

Abre `Content/_TFG/Maps/Lvl_Pruebas`. El suelo y la fachada que se ven no tienen colisión, como un splat. Lo que te sostiene son dos `ProxyCollisionActor`.

- [ ] Andas por el suelo y chocas con la fachada.
- [ ] `Tab` muestra las métricas y las cajas translúcidas. Otra vez `Tab` las oculta.
- [ ] `F9` muestra la ruta del CSV y añade una fila.
- [ ] Al acercarte a un `BP_Hotspot`, `E` abre y cierra el texto. Al alejarte se cierra solo.

En el nivel de Pitiegua, arrastra `ProxyCollisionActor` desde **Place Actors** y escálalo sobre el suelo y las fachadas. Con escala 1 mide 1 metro. `Debug Color` cambia su color.
