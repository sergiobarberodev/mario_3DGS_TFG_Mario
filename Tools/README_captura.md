# Preparar la captura para COLMAP

## 1. Instalación (una sola vez)

```powershell
winget install Gyan.FFmpeg
python3.14 -m pip install pillow opencv-python pillow-heif
```

Abre una terminal nueva después de instalar FFmpeg. Solo hace falta para los vídeos, y `pillow-heif` solo para las fotos HEIC de iPhone.

## 2. El comando

Copia todas las fotos y los vídeos en una misma carpeta, sin subcarpetas y fuera del proyecto. Desde la raíz del proyecto:

```powershell
python3.14 Tools/prep_images.py C:\Capturas\Pitiegua C:\Capturas\Pitiegua_lista
```

- `Pitiegua_lista\images`: fotos válidas. Es la carpeta que se le da a COLMAP.
- `Pitiegua_lista\descartadas`: borrosas, subexpuestas y sobreexpuestas.
- `Docs/log_captura.txt`: resumen de cada ejecución.

Los originales no se modifican.

## 3. Si descarta demasiado o demasiado poco

Añade `--dry-run` para ver la nitidez y el brillo de cada foto sin escribir nada, y ajusta:

| Opción | Por defecto | Efecto |
|---|---|---|
| `--threshold` | 100 | Nitidez mínima. Bájala si descarta fotos buenas de paredes lisas |
| `--min-brightness` / `--max-brightness` | 35 / 220 | Brillo medio admitido, de 0 a 255 |
| `--fps` | 2 | Fotogramas por segundo que se sacan de cada vídeo |
| `--max-side` | 1800 | Lado máximo en píxeles |

Si repites con otro `--fps`, usa una carpeta de salida nueva para no mezclar fotogramas.
