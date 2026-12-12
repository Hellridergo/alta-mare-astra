"""Cria em build/ um único HTML com vídeo, comparações e GLBs embutidos."""
from base64 import b64encode
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
TYPES = {".mp4": "video/mp4", ".webp": "image/webp", ".jpg": "image/jpeg", ".glb": "model/gltf-binary"}


def embed(match):
    key, name = match.groups()
    if name == "media/alta-mare.mp4" and key == "href":
        return 'href="#filme" class="mp4-direto"'
    path = ROOT / name
    encoded = b64encode(path.read_bytes()).decode("ascii")
    return f'{key}="data:{TYPES[path.suffix]};base64,{encoded}"'


def main():
    page = (ROOT / "demo.html").read_text(encoding="utf-8")
    page = re.sub(r'(src|poster|href)="((?:media|models)/[\w.-]+)"', embed, page)
    # O MP4 é o maior recurso. Reutilize a URL de dados nos links de acesso direto.
    page = page.replace("</body>", """<script>
document.querySelectorAll('.mp4-direto').forEach(link => {
  link.href = filme.src;
  link.download = 'Alta-Mare.mp4';
});
</script>
</body>""")
    out = ROOT / "build" / "Alta-Mare-Demo.html"
    out.parent.mkdir(exist_ok=True)
    out.write_text(page, encoding="utf-8")
    print(f"{out.name} · {out.stat().st_size / 1e6:.1f} MB")


if __name__ == "__main__":
    main()
