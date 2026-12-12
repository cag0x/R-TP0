"""Example listener: the transcript as a Word document made from your own template (.docx or .dotx).

Each final result becomes a paragraph after the template's content, saved after every result. Needs python-docx
(MIT): py -m pip install python-docx. Run it on Windows while R-TP0 runs:

    py word_transcript.py MyTemplate.dotx transcript.docx
"""

import io
import sys
import zipfile

import docx

DOTX = "application/vnd.openxmlformats-officedocument.wordprocessingml.template.main+xml"
DOCX = "application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"


def open_template(path):
    """Opens a .docx, or a .dotx (python-docx reads only documents: the template's content type is swapped)."""
    with open(path, "rb") as f:
        data = f.read()
    source = zipfile.ZipFile(io.BytesIO(data))
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as target:
        for item in source.infolist():
            body = source.read(item.filename)
            if item.filename == "[Content_Types].xml":
                body = body.replace(DOTX.encode(), DOCX.encode())
            target.writestr(item, body)
    return docx.Document(io.BytesIO(out.getvalue()))


def add_result(document, result):
    """Adds a final result as a paragraph, its time first; returns whether it added one."""
    if "final" not in result["flags"] or not result["text"].strip():
        return False
    paragraph = document.add_paragraph()
    seconds = max(result["start_ms"], 0) // 1000
    paragraph.add_run(f"{seconds // 3600:02}:{seconds // 60 % 60:02}:{seconds % 60:02}  ").italic = True
    paragraph.add_run(result["text"].strip())
    return True


def main(template, output):
    """Listens until the app closes, saving the document after each final result."""
    import r_tp0_results as rtp0

    document = open_template(template)
    for result in rtp0.listen():
        if add_result(document, result):
            document.save(output)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("usage: py word_transcript.py <template.docx|.dotx> <output.docx>")
    main(sys.argv[1], sys.argv[2])
