"""Prepara la captura para COLMAP / 3DGS en un solo comando.

Extrae fotogramas de los vídeos, redimensiona, y aparta lo borroso y lo mal expuesto.

Uso:          python prep_images.py captura salida
              python prep_images.py captura salida --threshold 60 --fps 1
              python prep_images.py captura salida --dry-run   (solo muestra los valores)

Entrada:      carpeta con fotos, vídeos .mp4/.mov o ambos (no mira en subcarpetas)
Resultado:    salida/images        fotos válidas (entrada de COLMAP)
              salida/descartadas   borrosas, subexpuestas y sobreexpuestas
              Docs/log_captura.txt resumen de cada ejecución
Los originales no se modifican. Instalación y ejemplos: README_captura.md
"""

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
import time
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime
from pathlib import Path

import cv2
import numpy as np
from PIL import ExifTags, Image, ImageOps

try:
    from pillow_heif import register_heif_opener
    register_heif_opener()
    HEIF_SUPPORT = True
except ImportError:
    HEIF_SUPPORT = False

HEIF_EXTENSIONS = {".heic", ".heif"}
PHOTO_EXTENSIONS = {".jpg", ".jpeg", ".png", ".tif", ".tiff", ".webp"} | HEIF_EXTENSIONS
VIDEO_EXTENSIONS = {".mp4", ".mov"}
LOG_FILE = Path(__file__).resolve().parent.parent / "Docs" / "log_captura.txt"


def extract_frames(video, folder, fps):
    """Guarda en folder los fotogramas del vídeo. Devuelve sus rutas y el error de ffmpeg, si lo hay."""
    folder.mkdir()
    pattern = f"{video.stem.replace('%', '%%')}_%05d.jpg"
    command = ["ffmpeg", "-nostdin", "-v", "error", "-i", str(video.resolve()),
               "-vf", f"fps={fps}", "-q:v", "2", pattern]
    result = subprocess.run(command, cwd=folder, capture_output=True, encoding="utf-8", errors="replace")
    frames = sorted(folder.iterdir())
    if result.returncode or not frames:
        return frames, result.stderr.strip() or "no se ha extraído ningún fotograma"
    return frames, None


def output_names(files):
    """Nombre de salida de cada foto, sin choques (IMG_1.jpg e IMG_1.heic)."""
    names, used = {}, set()
    for file in files:
        ext = ".png" if file.suffix.lower() == ".png" else ".jpg"
        name, n = file.stem + ext, 2
        while name.lower() in used:
            name, n = f"{file.stem}_{n}{ext}", n + 1
        used.add(name.lower())
        names[file] = name
    return names


def classify(img, args):
    """Devuelve nitidez, brillo medio y motivo de descarte (None si la foto es válida)."""
    gray = np.asarray(img.convert("L"))
    sharpness = cv2.Laplacian(gray, cv2.CV_64F).var()  # Cuanto más baja, más borrosa
    brightness = gray.mean()
    # La exposición va primero: una foto casi negra o quemada también sale "borrosa"
    if brightness < args.min_brightness:
        reason = "subexpuesta"
    elif brightness > args.max_brightness:
        reason = "sobreexpuesta"
    elif sharpness < args.threshold:
        reason = "borrosa"
    else:
        reason = None
    return sharpness, brightness, reason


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
    # Se mide ya redimensionada, para que los umbrales sean comparables entre cámaras
    sharpness, brightness, reason = classify(img, args)

    if not args.dry_run:
        folder, other = ("descartadas", "images") if reason else ("images", "descartadas")
        options = {"exif": exif, "icc_profile": icc}
        if name.endswith(".jpg"):
            img = img.convert("L" if img.mode == "L" else "RGB")
            options.update(quality=95, subsampling=0)
        img.save(args.output / folder / name, **options)
        # Si otra ejecución con distinto umbral la dejó en la otra carpeta, quitar esa copia
        (args.output / other / name).unlink(missing_ok=True)
    return sharpness, brightness, reason


def parse_args():
    parser = argparse.ArgumentParser(description="Prepara fotos y vídeos para COLMAP / 3DGS.")
    parser.add_argument("input", type=Path, help="carpeta con las fotos y los vídeos originales")
    parser.add_argument("output", type=Path, help="carpeta de salida")
    parser.add_argument("--fps", type=float, default=2.0, help="fotogramas por segundo de vídeo (2)")
    parser.add_argument("--max-side", type=int, default=1800, help="lado máximo en px (1800)")
    parser.add_argument("--threshold", type=float, default=100.0, help="nitidez mínima (100)")
    parser.add_argument("--min-brightness", type=float, default=35.0, help="brillo medio mínimo, de 0 a 255 (35)")
    parser.add_argument("--max-brightness", type=float, default=220.0, help="brillo medio máximo, de 0 a 255 (220)")
    parser.add_argument("--dry-run", action="store_true", help="muestra los valores sin escribir nada")
    args = parser.parse_args()

    if not args.input.is_dir():
        parser.error(f"no existe la carpeta {args.input}")
    if args.input.resolve() in {(args.output / d).resolve() for d in ("images", "descartadas")}:
        parser.error("la salida sobrescribiría los originales: elige otra carpeta")

    files = sorted(args.input.iterdir())
    photos = [f for f in files if f.suffix.lower() in PHOTO_EXTENSIONS]
    videos = [f for f in files if f.suffix.lower() in VIDEO_EXTENSIONS]
    if not photos and not videos:
        parser.error(f"no hay fotos ni vídeos en {args.input}")
    if videos and not shutil.which("ffmpeg"):
        parser.error("hay vídeos y falta ffmpeg. Instálalo con: winget install Gyan.FFmpeg")
    if not HEIF_SUPPORT and any(f.suffix.lower() in HEIF_EXTENSIONS for f in photos):
        parser.error("hay fotos HEIC. Instala el lector con: pip install pillow-heif")
    return args, photos, videos


def main():
    args, photos, videos = parse_args()
    start = time.perf_counter()
    if not args.dry_run:
        for folder in ("images", "descartadas"):
            (args.output / folder).mkdir(parents=True, exist_ok=True)

    reasons, errors = Counter(), 0
    with tempfile.TemporaryDirectory(prefix="captura_") as temp:
        files = list(photos)
        for i, video in enumerate(videos):
            print(f"Extrayendo fotogramas de {video.name}...", flush=True)
            frames, error = extract_frames(video, Path(temp) / str(i), args.fps)
            files += frames
            if error:
                errors += 1
                print(f"{video.name}: ERROR {error}", file=sys.stderr)

        names = output_names(files)
        with ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as pool:
            jobs = {file: pool.submit(process, file, names[file], args) for file in files}
            for file, job in jobs.items():
                try:
                    sharpness, brightness, reason = job.result()
                except Exception as error:  # Una foto dañada no detiene el lote
                    errors += 1
                    reasons["error"] += 1
                    print(f"{file.name}: ERROR {error}", file=sys.stderr)
                    continue
                reasons[reason] += 1
                print(f"{names[file]}: nitidez {sharpness:.1f}, brillo {brightness:.0f}"
                      f"{'  ' + reason.upper() if reason else ''}")

    discarded = reasons["borrosa"] + reasons["subexpuesta"] + reasons["sobreexpuesta"]
    minutes, seconds = divmod(round(time.perf_counter() - start), 60)
    summary = "\n".join([
        f"Total inicial: {len(files)} ({len(photos)} fotos y {len(files) - len(photos)} fotogramas de {len(videos)} vídeos)",
        f"Descartadas:   {discarded} ({reasons['borrosa']} borrosas, {reasons['subexpuesta']} subexpuestas, "
        f"{reasons['sobreexpuesta']} sobreexpuestas)",
        f"Válidas:       {reasons[None]}",
        f"Errores:       {errors}",
        f"Tiempo total:  {minutes} min {seconds} s",
    ])
    print(f"\n{summary}")

    if not args.dry_run:
        LOG_FILE.parent.mkdir(exist_ok=True)
        with LOG_FILE.open("a", encoding="utf-8") as log:
            log.write(f"[{datetime.now():%Y-%m-%d %H:%M}] {args.input.resolve()}\n"
                      f"Ajustes:       fps={args.fps:g}, lado={args.max_side}, nitidez>={args.threshold:g}, "
                      f"brillo={args.min_brightness:g}-{args.max_brightness:g}\n{summary}\n\n")
        print(f"Resumen guardado en {LOG_FILE}")

        old = {f.name for f in (args.output / "images").iterdir()} - set(names.values())
        if old:
            print(f"AVISO: en {args.output / 'images'} hay {len(old)} archivos de otra ejecución. "
                  "Bórralos si no los quieres en COLMAP.", file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
