"""Genera modelos 3D con la API de Tripo (v3) y los deja listos para el flujo Blender -> Unreal de Dreaming.

Solo usa la biblioteca estándar de Python (3.9 o más nuevo): no hay que instalar nada.

La API key NUNCA va en el repo. El script la busca, por este orden:
  1. la variable de entorno TRIPO_API_KEY
  2. el archivo tools/tripo/.tripo_key (está en .gitignore)

Ejemplos (desde la carpeta del proyecto):
    python tools/tripo/tripo.py saldo
    python tools/tripo/tripo.py texto "peluche de conejo con un ojo de botón, aspecto gastado" --nombre BunnyPlush --categoria Props --altura 40
    python tools/tripo/tripo.py imagen boceto.png --nombre ToyRobot --categoria Enemies --altura 150
    python tools/tripo/tripo.py multivista frente.png izquierda.png detras.png derecha.png --nombre Wardrobe --categoria Props
    python tools/tripo/tripo.py lote tools/tripo/lote_ejemplo.json
    python tools/tripo/tripo.py descargar <task_id> --nombre BunnyPlush --categoria Props   (recupera una tarea ya hecha)

Qué hace cada encargo:
  1. Crea la tarea en Tripo y espera a que termine (enseña el progreso).
  2. Descarga el GLB (y la imagen de vista previa si la hay) a Art/Tripo/<Categoria>/<Nombre>/.
  3. Si encuentra Blender, lo pasa por tools/tripo/tripo_a_fbx.py: centra el pivote en la base, lo escala a la
     altura pedida y exporta Art/FBX/Tripo/<Categoria>/SM_<Nombre>.fbx en centímetros, como el resto de assets.
  4. Luego, en Unreal: Herramientas > Ejecutar script de Python... > tools/unreal/importar_tripo.py
"""

import argparse
import json
import mimetypes
import os
import shutil
import subprocess
import sys
import time
import urllib.error
import urllib.request
import uuid

API = os.environ.get("TRIPO_API_BASE", "https://openapi.tripo3d.ai/v3")
# Versión de generación 3D. En v3 es obligatoria; v2.5 se retiró el 1-12-2026.
DEFAULT_MODEL = os.environ.get("TRIPO_MODEL", "v3.1-20260211")

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
ART = os.path.join(ROOT, "Art")
KEY_FILE = os.path.join(HERE, ".tripo_key")
CATEGORIES = ("Bosses", "Characters", "Enemies", "House", "Props", "Weapons", "World")


class TripoError(Exception):
    pass


# ------------------------------------------------------------------------------------------
# API
# ------------------------------------------------------------------------------------------

def api_key():
    key = os.environ.get("TRIPO_API_KEY", "").strip()
    if not key and os.path.isfile(KEY_FILE):
        with open(KEY_FILE, encoding="utf-8") as f:
            key = f.read().strip()
    if not key:
        raise TripoError(
            "No hay API key de Tripo. Ponla en la variable de entorno TRIPO_API_KEY "
            "o en tools/tripo/.tripo_key (ese archivo no se sube a git).")
    return key


def _request(method, path, body=None, data=None, content_type=None, timeout=120):
    url = path if path.startswith("http") else API + path
    headers = {"Authorization": "Bearer " + api_key(), "User-Agent": "dreaming-tripo/1.0"}
    if body is not None:
        data = json.dumps(body).encode("utf-8")
        content_type = "application/json"
    if content_type:
        headers["Content-Type"] = content_type
    req = urllib.request.Request(url, data=data, headers=headers, method=method)
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            raw = r.read()
    except urllib.error.HTTPError as e:
        raw = e.read()
        try:
            msg = json.loads(raw)
        except ValueError:
            msg = raw.decode("utf-8", "replace")[:500]
        if e.code == 401:
            raise TripoError("Tripo rechaza la API key (401). Revisa TRIPO_API_KEY.")
        raise TripoError("Tripo respondió %d en %s: %s" % (e.code, path, msg))
    except urllib.error.URLError as e:
        raise TripoError("No pude conectar con Tripo (%s): %s" % (url, e.reason))
    try:
        res = json.loads(raw)
    except ValueError:
        raise TripoError("Respuesta no válida de Tripo en %s" % path)
    if isinstance(res, dict) and res.get("code", 0) != 0:
        raise TripoError("Error de Tripo %s: %s" % (res.get("code"), res.get("message") or res.get("error_message") or res))
    return res


def balance():
    res = _request("GET", "/account/balance")
    return res.get("data", res)


def upload(path):
    """Sube una imagen y devuelve (file_token, tipo)."""
    ext = os.path.splitext(path)[1].lower().lstrip(".")
    ext = {"jpeg": "jpg"}.get(ext, ext)
    if ext not in ("png", "jpg", "webp"):
        raise TripoError("Formato de imagen no admitido: %s (usa png, jpg o webp)" % path)
    boundary = "----dreaming" + uuid.uuid4().hex
    mime = mimetypes.guess_type(path)[0] or "application/octet-stream"
    with open(path, "rb") as f:
        payload = f.read()
    body = b"".join([
        ("--%s\r\n" % boundary).encode(),
        ('Content-Disposition: form-data; name="file"; filename="%s"\r\n' % os.path.basename(path)).encode(),
        ("Content-Type: %s\r\n\r\n" % mime).encode(),
        payload,
        ("\r\n--%s--\r\n" % boundary).encode(),
    ])
    res = _request("POST", "/files", data=body, content_type="multipart/form-data; boundary=" + boundary)
    token = res["data"].get("file_token") or res["data"].get("image_token")
    print("  subida %s -> %s" % (os.path.basename(path), token))
    return token, ext


def _options(job):
    """Opciones comunes de generación a partir de un encargo (dict)."""
    o = {"model": job.get("model") or DEFAULT_MODEL}
    for key in ("face_limit", "texture_quality", "geometry_quality", "negative_prompt", "orientation"):
        if job.get(key) not in (None, ""):
            o[key] = job[key]
    o["texture"] = bool(job.get("texture", True))
    o["pbr"] = bool(job.get("pbr", True))
    if job.get("quad"):
        o["quad"] = True
    if o["model"].startswith("P1"):
        # P1 no admite estos campos: hay que omitirlos
        for key in ("quad", "geometry_quality", "smart_low_poly", "generate_parts"):
            o.pop(key, None)
    return o


def create_task(job):
    kind = job["tipo"]
    body = _options(job)
    if kind == "texto":
        body["prompt"] = job["prompt"]
        endpoint = "/generation/text-to-model"
    elif kind == "imagen":
        token, ext = upload(job["imagenes"][0])
        body["file"] = {"type": ext, "file_token": token}
        endpoint = "/generation/image-to-model"
    elif kind == "multivista":
        files = []
        for p in job["imagenes"]:
            if p:
                token, ext = upload(p)
                files.append({"type": ext, "file_token": token})
            else:
                files.append({})  # vista que falta (solo la de frente es obligatoria)
        body["files"] = files
        endpoint = "/generation/multiview-to-model"
    else:
        raise TripoError("Tipo de encargo desconocido: %s" % kind)
    res = _request("POST", endpoint, body)
    task_id = res["data"]["task_id"]
    print("  tarea %s creada (%s, %s)" % (task_id, kind, body["model"]))
    return task_id


def wait(task_id, timeout=1800):
    start = time.time()
    last = None
    while True:
        data = _request("GET", "/tasks/" + task_id)["data"]
        status = data.get("status")
        line = "%s %s%%" % (status, data.get("progress", 0))
        if line != last:
            print("  " + line)
            last = line
        if status == "success":
            return data
        if status in ("failed", "cancelled", "banned", "expired", "unknown"):
            raise TripoError("La tarea %s terminó en '%s': %s (%s)" % (
                task_id, status, data.get("error_message", ""), data.get("error_code", "")))
        if time.time() - start > timeout:
            raise TripoError("La tarea %s sigue sin terminar tras %d s; recupérala luego con 'descargar'" % (task_id, timeout))
        time.sleep(4)


def _download(url, dest):
    req = urllib.request.Request(url, headers={"User-Agent": "dreaming-tripo/1.0"})
    with urllib.request.urlopen(req, timeout=300) as r, open(dest, "wb") as f:
        shutil.copyfileobj(r, f)
    print("  descargado %s (%.1f MB)" % (os.path.relpath(dest, ROOT), os.path.getsize(dest) / 1e6))


def model_url(output):
    # v3 junta pbr_model / model / base_model en model_url; se aceptan los nombres de v2 por si acaso
    for key in ("model_url", "pbr_model", "model", "base_model"):
        v = output.get(key)
        if isinstance(v, dict):
            v = v.get("url")
        if v:
            return v
    return None


# ------------------------------------------------------------------------------------------
# Encargos
# ------------------------------------------------------------------------------------------

def find_blender():
    cand = [os.environ.get("BLENDER"), shutil.which("blender")]
    base = r"C:\Program Files\Blender Foundation"
    if os.path.isdir(base):
        for d in sorted(os.listdir(base), reverse=True):
            cand.append(os.path.join(base, d, "blender.exe"))
    cand.append("/Applications/Blender.app/Contents/MacOS/Blender")
    return next((c for c in cand if c and os.path.isfile(c)), None)


def to_fbx(glb, job):
    blender = job.get("blender") or find_blender()
    if not blender:
        print("  (no encuentro Blender: pon la ruta en la variable BLENDER o usa --blender; el GLB ya está descargado)")
        return None
    out = os.path.join(ART, "FBX", "Tripo", job["categoria"], "SM_%s.fbx" % job["nombre"])
    cmd = [blender, "--background", "--factory-startup", "--python", os.path.join(HERE, "tripo_a_fbx.py"), "--",
           glb, out, "--altura", str(job.get("altura") or 0)]
    if job.get("frente"):
        cmd += ["--frente", job["frente"]]
    print("  Blender: normalizando y exportando FBX...")
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0 or not os.path.isfile(out):
        tail = "\n".join((r.stdout + r.stderr).splitlines()[-15:])
        raise TripoError("Blender no pudo convertir %s:\n%s" % (glb, tail))
    for l in r.stdout.splitlines():
        if l.startswith("[Tripo]"):
            print("  " + l)
    print("  listo: %s" % os.path.relpath(out, ROOT))
    return out


def finish(task_id, data, job):
    folder = os.path.join(ART, "Tripo", job["categoria"], job["nombre"])
    os.makedirs(folder, exist_ok=True)
    out = data.get("output") or {}
    url = model_url(out)
    if not url:
        raise TripoError("La tarea %s no trae modelo: %s" % (task_id, out))
    glb = os.path.join(folder, job["nombre"] + ".glb")
    _download(url, glb)
    preview = out.get("rendered_image_url") or out.get("rendered_image")
    if isinstance(preview, dict):
        preview = preview.get("url")
    if preview:
        try:
            _download(preview, os.path.join(folder, "preview.webp"))
        except Exception as exc:  # la vista previa es opcional
            print("  (sin vista previa: %s)" % exc)
    meta = {k: v for k, v in job.items() if k not in ("blender",)}
    meta.update({"task_id": task_id, "credits": data.get("credits_consumed", data.get("consumed_credit")),
                 "created_at": data.get("created_at", data.get("create_time"))})
    with open(os.path.join(folder, "tripo.json"), "w", encoding="utf-8") as f:
        json.dump(meta, f, ensure_ascii=False, indent=2)
    if not job.get("sin_blender"):
        to_fbx(glb, job)
    return glb


def run_job(job):
    job.setdefault("categoria", "Props")
    if job["categoria"] not in CATEGORIES:
        print("  aviso: categoría '%s' nueva (las de siempre: %s)" % (job["categoria"], ", ".join(CATEGORIES)))
    print("== %s/%s" % (job["categoria"], job["nombre"]))
    task_id = job.get("task_id") or create_task(job)
    data = wait(task_id)
    return finish(task_id, data, job)


# ------------------------------------------------------------------------------------------
# Línea de comandos
# ------------------------------------------------------------------------------------------

def _common(p):
    p.add_argument("--nombre", required=True, help="Nombre del asset sin prefijo (queda SM_<Nombre>)")
    p.add_argument("--categoria", default="Props", help="Carpeta en Art/FBX/Tripo y /Game/Dreaming/Tripo (Props, Enemies...)")
    p.add_argument("--altura", type=float, default=0, help="Altura final en cm (0 = la que traiga)")
    p.add_argument("--frente", choices=("-Y", "+Y", "+X", "-X"), help="Hacia dónde mira el modelo en Blender si no es -Y")
    p.add_argument("--model", default=DEFAULT_MODEL, help="Versión de Tripo (por defecto %s)" % DEFAULT_MODEL)
    p.add_argument("--caras", dest="face_limit", type=int, help="Límite de caras (p. ej. 10000 para props)")
    p.add_argument("--geometria", dest="geometry_quality", choices=("standard", "detailed"))
    p.add_argument("--textura-calidad", dest="texture_quality", choices=("standard", "detailed", "extreme"))
    p.add_argument("--sin-textura", dest="texture", action="store_false")
    p.add_argument("--sin-pbr", dest="pbr", action="store_false")
    p.add_argument("--quad", action="store_true", help="Malla en quads")
    p.add_argument("--sin-blender", action="store_true", help="Solo descargar el GLB")
    p.add_argument("--blender", help="Ruta a blender.exe si no lo encuentra solo")


def main(argv=None):
    ap = argparse.ArgumentParser(description="Genera modelos con Tripo para Dreaming")
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("saldo", help="Créditos disponibles")

    p = sub.add_parser("texto", help="Modelo a partir de una descripción")
    p.add_argument("prompt")
    p.add_argument("--negativo", dest="negative_prompt")
    _common(p)

    p = sub.add_parser("imagen", help="Modelo a partir de una imagen")
    p.add_argument("imagen")
    _common(p)

    p = sub.add_parser("multivista", help="Modelo a partir de 4 vistas: frente izquierda detrás derecha ('-' si falta)")
    p.add_argument("imagenes", nargs=4)
    _common(p)

    p = sub.add_parser("descargar", help="Recupera una tarea ya creada")
    p.add_argument("task_id")
    _common(p)

    p = sub.add_parser("lote", help="Varios encargos desde un JSON (ver lote_ejemplo.json)")
    p.add_argument("archivo")
    p.add_argument("--blender")
    p.add_argument("--sin-blender", action="store_true")

    p = sub.add_parser("convertir", help="Solo pasar por Blender un GLB ya descargado")
    p.add_argument("glb")
    _common(p)

    a = ap.parse_args(argv)
    try:
        if a.cmd == "saldo":
            b = balance()
            print("Saldo: %s créditos (%s reservados)" % (b.get("balance"), b.get("frozen")))
            return 0
        if a.cmd == "lote":
            with open(a.archivo, encoding="utf-8") as f:
                jobs = json.load(f)
            fails = []
            for job in jobs:
                job.setdefault("blender", a.blender)
                job.setdefault("sin_blender", a.sin_blender)
                try:
                    run_job(job)
                except TripoError as exc:
                    print("  ERROR: %s" % exc)
                    fails.append(job.get("nombre"))
            print("Hecho: %d de %d" % (len(jobs) - len(fails), len(jobs)) + (" (fallaron: %s)" % ", ".join(fails) if fails else ""))
            return 1 if fails else 0
        job = {k: v for k, v in vars(a).items() if v is not None and k != "cmd"}
        if a.cmd == "convertir":
            job.pop("glb")
            to_fbx(os.path.abspath(a.glb), job)
            return 0
        if a.cmd == "imagen":
            job["imagenes"] = [job.pop("imagen")]
        if a.cmd == "multivista":
            job["imagenes"] = [None if i == "-" else i for i in job["imagenes"]]
        job["tipo"] = {"descargar": "texto"}.get(a.cmd, a.cmd)
        run_job(job)
        return 0
    except TripoError as exc:
        print("ERROR: %s" % exc, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
