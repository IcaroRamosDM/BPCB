"""Exercise the command-line interface with synthetic records and no connected devices."""

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

CORE = Path(sys.argv[1]).resolve()
LABELS = {
    "pt-BR": ("Pacote ausente ou grande demais.", "Relatório de ensaio", "Medições e critérios"),
    "en": ("Package missing or too large.", "Test report", "Measurements and criteria"),
    "es": ("Paquete ausente o demasiado grande.", "Informe de prueba", "Mediciones y criterios"),
}


def execute(root, *arguments, code=0, lang="pt-BR"):
    result = subprocess.run(
        [CORE, *arguments],
        cwd=root,
        env={**os.environ, "BPCB_LANG": lang},
        capture_output=True,
        text=True,
        timeout=8,
    )
    if result.returncode != code:
        raise AssertionError((result.returncode, result.stderr))
    return result


def make_record(root):
    record = {
        "format": "bpcb.result",
        "status": "ok",
        "started_at": "2026-01-10T12:00:00Z",
        "board_id": "placa-1",
        "identity": {"operator": "Operador Sintético", "device": "Tensão simulada"},
        "snapshot": {"test_definition": {"title": "Teste do operador"}, "components": {}},
        "events": [{"type": "measurement", "label": "Leitura A", "value": 4.25, "unit": "V"}],
    }
    path = root / "sample.json"
    path.write_text(json.dumps(record), encoding="utf-8")
    return path


def check_report(root, lang, source, title, heading):
    path = root / (lang + ".pdf")
    execute(root, "--lang", lang, "report-record", source, path)
    previous = path.read_bytes()
    assert previous.startswith(b"%PDF")
    execute(root, "--lang", lang, "report-record", source, path, code=1)
    assert path.read_bytes() == previous
    if shutil.which("pdftotext"):
        report = subprocess.check_output(["pdftotext", path, "-"], text=True, timeout=8)
        for phrase in (title, heading, "Operador Sintético", "Tensão simulada", "Leitura A"):
            assert phrase in report, (lang, phrase, report)
    else:
        print("pdftotext unavailable. PDF text comparison skipped.")


def main():
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        source = make_record(root)
        original = source.read_bytes()
        execute(root, "--lang", "unknown", code=2)
        adapters = None
        for language, (missing, title, heading) in LABELS.items():
            result = execute(root, "--lang", language, "inspect", "absent.bancada", code=1)
            assert not result.stdout and result.stderr.strip() == missing
            via_environment = execute(root, "inspect", "absent.bancada", code=1, lang=language)
            assert via_environment.stderr == result.stderr
            result = execute(root, "--lang", language, "comm-catalog")
            catalog = json.loads(result.stdout)
            keys = [(adapter["id"], adapter["buses"]) for adapter in catalog]
            if adapters is None:
                adapters = keys
            assert keys == adapters
            check_report(root, language, source, title, heading)
            assert original == source.read_bytes()
            print(language, len(keys), title)


if __name__ == "__main__":
    main()
