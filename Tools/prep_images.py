# Extraer fotogramas de un vídeo de móvil a 2 fps (para 1 fps, cambia fps=2 por fps=1):
#
#   mkdir fotogramas
#   ffmpeg -i video.mp4 -vf fps=2 -q:v 2 fotogramas/frame_%05d.jpg
#
"""Prepara fotos para COLMAP / 3DGS: las redimensiona y aparta las borrosas.

Instalación:  pip install pillow opencv-python
              pip install pillow-heif      (solo para fotos HEIC de iPhone)
Uso:          python prep_images.py fotos salida
              python prep_images.py fotos salida --threshold 60
              python prep_images.py fotos salida --dry-run   (solo muestra la nitidez)

Resultado:    salida/images   fotos nítidas (entrada de COLMAP)
              salida/blurry   fotos borrosas
Los originales no se modifican.
"""

import argparse
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import cv2
import numpy as np
from PIL import ExifTags, Image, ImageOps

try:
    from pillow_heif import register_heif_opener
    register_heif_opener()
except ImportError:
    pass

EXTENSIONS = {".jpg", ".jpeg", ".png", ".tif", ".tiff", ".webp", ".heic", ".heif"}


def sharpness(img):
    """Varianza del Laplaciano: cuanto más baja, más borrosa."""
    return cv2.Laplacian(np.asarray(img.convert("L")), cv2.CV_64F).var()


def output_names(files):
    """Nombre de salida de cada foto, sin choques (IMG_1.jpg e IMG_1.heic)."""
    names, used = {}, set()
    for file in files:
        ext = ".png" if file.suffix.lower() == ".png" else ".jpg"
        name = file.stem + ext
        if name.lower() in used:
            name = f"{file.stem}_{file.suffix[1:].lower()}{ext}"
        used.add(name.lower())
        names[file] = name
    return names


def process(file, name, args):
    with Image.open(file) as src:
        exif = src.getexif()
        icc = src.info.get("icc_profile")
        img = ImageOps.exif_transpose(src)

    # El giro queda aplicado en los píxeles. El resto del EXIF no cambia: COLMAP
    # calcula la focal con proporciones que siguen siendo válidas tras redimensionar.
    if ExifTags.Base.Orientation in exif:
        exif[ExifTags.Base.Orientation] = 1

    img.thumbnail((args.max_side, args.max_side), Image.Resampling.LANCZOS, reducing_gap=None)
    score = sharpness(img)  # Se mide ya redimensionada, para que el umbral sea comparable
    blurry = score < args.threshold

    if not args.dry_run:
        folder, other = ("blurry", "images") if blurry else ("images", "blurry")
        options = {"exif": exif, "icc_profile": icc}
        if name.endswith(".jpg"):
            img = img.convert("L" if img.mode == "L" else "RGB")
            options.update(quality=95, subsampling=0)
        img.save(args.output / folder / name, **options)
        # Si otra ejecución con distinto umbral la dejó en la otra carpeta, quitar esa copia
        (args.output / other / name).unlink(missing_ok=True)
    return score, blurry


def main():
    parser = argparse.ArgumentParser(description="Redimensiona fotos y aparta las borrosas.")
    parser.add_argument("input", type=Path, help="carpeta con las fotos originales")
    parser.add_argument("output", type=Path, help="carpeta de salida")
    parser.add_argument("--max-side", type=int, default=1800, help="lado máximo en px (1800)")
    parser.add_argument("--threshold", type=float, default=100.0, help="nitidez mínima (100)")
    parser.add_argument("--dry-run", action="store_true", help="muestra la nitidez sin escribir nada")
    args = parser.parse_args()

    if not args.input.is_dir():
        parser.error(f"no existe la carpeta {args.input}")
    if args.input.resolve() in {(args.output / d).resolve() for d in ("images", "blurry")}:
        parser.error("la salida sobrescribiría los originales: elige otra carpeta")

    files = sorted(f for f in args.input.iterdir() if f.suffix.lower() in EXTENSIONS)
    if not files:
        parser.error(f"no hay fotos en {args.input}")
    if not args.dry_run:
        for folder in ("images", "blurry"):
            (args.output / folder).mkdir(parents=True, exist_ok=True)

    names = output_names(files)
    blurry_count, errors = 0, 0
    with ThreadPoolExecutor() as pool:
        jobs = {file: pool.submit(process, file, names[file], args) for file in files}
        for file, job in jobs.items():
            try:
                score, blurry = job.result()
            except Exception as error:  # Una foto dañada no detiene el lote
                errors += 1
                print(f"{file.name}: ERROR {error}", file=sys.stderr)
                continue
            blurry_count += blurry
            print(f"{file.name}: {score:.1f}{'  BORROSA' if blurry else ''}")

    sharp_count = len(files) - blurry_count - errors
    print(f"\nNítidas: {sharp_count} | Borrosas: {blurry_count} | Errores: {errors}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
