
import os
from pathlib import Path
from PIL import Image, ImageOps

RAW_DIR = Path("raw_images")
OUT_DIR = Path("sd_card")
MANIFEST_FILE = Path("manifest.txt")
CREDITS_FILE = Path("IMAGES.md")

TARGET_SIZE = (320, 192)
VALID_EXTS = {".jpg", ".jpeg", ".png", ".webp", ".bmp", ".gif"}

def load_manifest():
    entries = []
    if MANIFEST_FILE.exists():
        for line in MANIFEST_FILE.read_text(encoding="utf-8").splitlines():
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            parts = [p.strip() for p in line.split("|")]
            filename = parts[0]
            url = parts[1] if len(parts) > 1 else "TODO: Add Wikimedia URL"
            license_tag = parts[2] if len(parts) > 2 else "Public Domain / CC0"
            entries.append((filename, url, license_tag))
    else:
        files = sorted(
            [f.name for f in RAW_DIR.iterdir() if f.is_file() and f.suffix.lower() in VALID_EXTS]
        )
        for f in files[:25]:
            entries.append((f, "TODO: Add Wikimedia URL", "Public Domain / CC0"))
    return entries[:25]

def main():
    OUT_DIR.mkdir(exist_ok=True)
    entries = load_manifest()

    if not entries:
        print(f"No images found. Put your images in '{RAW_DIR}/' and run again.")
        return

    md_lines = [
        "# Advent Calendar Image Sources",
        "",
        "All images included on the SD card (`01.jpg` – `25.jpg`) are sourced from Wikimedia Commons under U.S. Public Domain or CC0 status.",
        "",
        "| SD File | Original File | Source URL | Status |",
        "| :--- | :--- | :--- | :--- |"
    ]

    for idx, (filename, url, license_tag) in enumerate(entries, start=1):
        src_path = RAW_DIR / filename
        if not src_path.exists():
            print(f"[SKIP] Missing file: {src_path}")
            continue

        out_name = f"{idx:02d}.jpg"
        out_path = OUT_DIR / out_name

        with Image.open(src_path) as img:
            # Flatten transparency onto a dark winter navy background if PNG/GIF has alpha
            if img.mode in ("RGBA", "LA") or (img.mode == "P" and "transparency" in img.info):
                bg = Image.new("RGB", img.size, (10, 20, 40))
                bg.paste(img.convert("RGBA"), mask=img.convert("RGBA").split()[3])
                img = bg
            else:
                img = img.convert("RGB")

            # Scale and center-crop to exact 320x192 without stretching
            fitted = ImageOps.fit(img, TARGET_SIZE, method=Image.Resampling.LANCZOS)

            # Save strictly as baseline JPEG (progressive=False is required for TJpg_Decoder)
            fitted.save(out_path, format="JPEG", quality=88, progressive=False, optimize=True)

        md_lines.append(f"| `{out_name}` | `{filename}` | {url} | {license_tag} |")
        print(f"[OK] {filename} -> {out_path}")

    CREDITS_FILE.write_text("\n".join(md_lines) + "\n", encoding="utf-8")
    print(f"\nDone! Copy the contents of '{OUT_DIR}/' to your FAT32 microSD card.")
    print(f"Image source table saved to '{CREDITS_FILE}'.")

if __name__ == "__main__":
    main()
