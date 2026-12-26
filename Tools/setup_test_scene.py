"""Coloca en el nivel abierto 3 hotspots y 2 colisiones proxy de prueba, delante del PlayerStart.

Uso: en Unreal, con el nivel abierto, Tools > Execute Python Script... y elige este archivo.
Después guarda el nivel con Ctrl+S. Si lo ejecutas otra vez, sustituye los actores que creó antes.
Se puede deshacer con Ctrl+Z.
"""

import unreal

TAG = "TfgEscenaPrueba"  # Marca lo que crea este script, para no tocar nada más
FOLDER = "TFG_Prueba"

# Posiciones en cm respecto al PlayerStart: (delante, derecha, altura sobre el suelo)
HOTSPOTS = [
    (unreal.HotspotType.HISTORIA, (450, -300, 130), "Pitiegua en 1812",
     "[Texto de ejemplo] El 22 de julio de 1812 se libró la batalla de los Arapiles, al sur de Salamanca. "
     "Aquí irá lo que ocurrió en Pitiegua durante aquella campaña."),
    (unreal.HotspotType.ARQUITECTURA, (450, 0, 130), "Fachada de Pitiegua",
     "[Texto de ejemplo] Aquí irán los materiales, la época y las reformas del edificio que se ve delante, "
     "y qué aspecto pudo tener en 1812."),
    (unreal.HotspotType.DETALLE_TECNICO, (450, 300, 130), "Cómo se ha digitalizado",
     "[Texto de ejemplo] Esta zona se reconstruye con 3D Gaussian Splatting a partir de fotografías. "
     "Aquí irán el número de fotos, el tiempo de entrenamiento y las gaussianas."),
]

# (nombre, posición, escala). Con escala 1, la caja mide 1 m
PROXIES = [
    ("Proxy_Pared", (1000, 0, 150), unreal.Vector(0.2, 4, 3)),
    ("Proxy_Bloque", (1000, 500, 75), unreal.Vector(1.5, 1.5, 1.5)),
]


def main():
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()

    starts = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.PlayerStart)
    if not starts:
        unreal.log_error("setup_test_scene: este nivel no tiene PlayerStart. Añade uno y repite.")
        return
    start = starts[0]
    origin, forward, right = start.get_actor_location(), start.get_actor_forward_vector(), start.get_actor_right_vector()
    rotation = unreal.Rotator(yaw=start.get_actor_rotation().yaw)

    def place(position):
        """Punto del nivel a la altura indicada sobre el suelo que haya debajo."""
        ahead, side, height = position
        point = origin + forward * ahead + right * side
        top, bottom = point + unreal.Vector(0, 0, 100), point - unreal.Vector(0, 0, 5000)
        hit = unreal.SystemLibrary.line_trace_single(
            world, top, bottom, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [],
            unreal.DrawDebugTrace.NONE, True)
        floor = hit.to_tuple()[4].z if hit else origin.z - 92  # Sin suelo: el punto más bajo del PlayerStart
        return unreal.Vector(point.x, point.y, floor + height)

    def spawn(actor_class, label, position):
        actor = actors.spawn_actor_from_class(actor_class, place(position), rotation)
        actor.set_actor_label(label)
        actor.set_folder_path(FOLDER)
        actor.tags = list(actor.tags) + [TAG]  # Conserva el tag ProxyCollision
        return actor

    with unreal.ScopedEditorTransaction("Escena de prueba del TFG"):
        for old in unreal.GameplayStatics.get_all_actors_with_tag(world, TAG):
            actors.destroy_actor(old)

        for hotspot_type, position, title, description in HOTSPOTS:
            hotspot = spawn(unreal.HotspotActor, "Hotspot_" + title.replace(" ", "_"), position)
            hotspot.set_editor_property("hotspot_type", hotspot_type)
            hotspot.set_editor_property("title", title)
            hotspot.set_editor_property("description", description)

        for label, position, scale in PROXIES:
            spawn(unreal.ProxyCollisionActor, label, position).set_actor_scale3d(scale)

    unreal.log(f"setup_test_scene: {len(HOTSPOTS)} hotspots y {len(PROXIES)} proxies en {world.get_name()}. "
               "Guarda el nivel con Ctrl+S.")


main()
