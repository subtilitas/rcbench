#!/usr/bin/env python3
"""Build the page of the models users handed in.

contributions/models.json lists the models: title, by whom, the original of
an adaptation, licence, files, pictures and the texts in English and German.
The page takes its frame and its stylesheet from the web help (help/site/),
and contributions/style.css adds what the models need.  The build copies the
files and the pictures beside the page, which loads nothing from elsewhere
and has no script.

    python3 tools/contributions_site.py              # build/contributions/
    python3 tools/contributions_site.py --out DIR    # into DIR
    python3 tools/contributions_site.py --check      # check, write nothing

A next model is an entry in models.json and its files:

- `by` made the model.  With `original` (name, author, url) it is an
  adaptation: the page names the original and its author, and `changes` lists
  what is different.  `original` is null for a work of its own.
- `files` and `pictures` are paths from the root of the repository; a picture
  is a PNG file and has a text, its caption.  The first one stands on top.
- `sections` are further lists with a title.
- A text may hold links as [text](target); a target is an https address or
  starts with ../ .

SPDX-License-Identifier: MIT
"""

import argparse
import html
import json
import pathlib
import re
import shutil
import string
import sys

import help_site
import web_nav

REPO = pathlib.Path(__file__).resolve().parent.parent
SOURCE = REPO / "contributions"
SITE = REPO / "help" / "site"
DEFAULT_OUT = REPO / "build" / "contributions"
SENTINEL = ".contributions-site"
LANGS = ("en", "de")
LANG_DIR = {"en": "", "de": "de/"}
DISCORD = "https://discord.gg/ZKQymC6pPE"  # opens the English channel
DISCORD_DE = "https://discord.gg/2Q2FcnFZ6j"  # opens the German channel
FILE_KINDS = (".step", ".stl", ".3mf")

WORDS = {
    "en": {
        "name": "rcbench: models from users",
        "title": "Models from users",
        "intro": "Cases and parts for the bench that users designed. Each "
                 "model names who made it, what it is based on and its "
                 "licence.",
        "adapted": "Adapted by {by} from [{name}]({url}) by {author}, {lic}.",
        "own": "By {by}, {lic}.",
        "download": "Download",
        "changes": "What is different from the original",
        "hand_in": "Hand in a model",
        "hand_in_text": [
            f"Post it on the [rcbench Discord]({DISCORD}):",
        ],
        "hand_in_items": [
            "the model as a STEP file",
            "what it is for, and what is different when it is based on "
            "another model",
            "whether you have printed and used it",
            "the name that is to stand on this page, and your consent to "
            "publish the model",
        ],
        "hand_in_licence":
            "An adaptation of a model of the bench carries the same licence, "
            "[CC BY-NC-SA 4.0]"
            "(https://creativecommons.org/licenses/by-nc-sa/4.0/).",
        "switch": "Deutsch",
        "configurator": "Bench configurator",
        "repository": "Repository",
    },
    "de": {
        "name": "rcbench: Modelle von Nutzern",
        "title": "Modelle von Nutzern",
        "intro": "Gehäuse und Teile für den Prüfstand, die Nutzer "
                 "konstruiert haben. Bei jedem Modell steht, von wem es ist, "
                 "worauf es beruht und welche Lizenz es hat.",
        "adapted": "Bearbeitung von {by} nach [{name}]({url}) von {author}, "
                   "{lic}.",
        "own": "Von {by}, {lic}.",
        "download": "Download",
        "changes": "Was anders ist als beim Original",
        "hand_in": "Ein Modell einreichen",
        "hand_in_text": [
            f"Stell es im [rcbench-Discord]({DISCORD_DE}) ein:",
        ],
        "hand_in_items": [
            "das Modell als STEP-Datei",
            "wofür es ist, und was anders ist, wenn es auf einem anderen "
            "Modell beruht",
            "ob du es gedruckt und benutzt hast",
            "den Namen, der auf dieser Seite stehen soll, und dein "
            "Einverständnis, das Modell zu veröffentlichen",
        ],
        "hand_in_licence":
            "Die Bearbeitung eines Modells des Prüfstands trägt dieselbe "
            "Lizenz, [CC BY-NC-SA 4.0]"
            "(https://creativecommons.org/licenses/by-nc-sa/4.0/deed.de).",
        "switch": "English",
        "configurator": "Prüfstand-Configurator",
        "repository": "Repository",
    },
}

LINK = re.compile(r"\[([^\]]+)\]\(([^)\s]+)\)")


def rich(text: str) -> str:
    """Render a text with its links.

    Args:
        text: Plain text with links as [text](target).

    Returns:
        HTML, everything but the links escaped.

    Raises:
        ValueError: A target is no https address and does not start with ../.
    """
    out, at = [], 0
    for hit in LINK.finditer(text):
        target = hit.group(2)
        if not target.startswith(("https://", "../")):
            raise ValueError(f"link target not allowed: {target}")
        rel = "" if target.startswith("../") else ' rel="noopener noreferrer"'
        out.append(html.escape(text[at:hit.start()]))
        out.append(f'<a href="{html.escape(target)}"{rel}>'
                   f"{html.escape(hit.group(1))}</a>")
        at = hit.end()
    return "".join(out) + html.escape(text[at:])


def texts(model: dict) -> list[tuple[str, object]]:
    """List every text of a model that needs both languages.

    Args:
        model: An entry of models.json.

    Returns:
        The place and the value of each text.
    """
    found = [("title", model.get("title")), ("summary", model.get("summary")),
             ("license.url", model.get("license", {}).get("url"))]
    found += [(f"pictures[{i}].text", p.get("text"))
              for i, p in enumerate(model.get("pictures", []))]
    found += [(f"changes[{i}]", c)
              for i, c in enumerate(model.get("changes", []))]
    for i, section in enumerate(model.get("sections", [])):
        found.append((f"sections[{i}].title", section.get("title")))
        found += [(f"sections[{i}].items[{k}]", item)
                  for k, item in enumerate(section.get("items", []))]
    return found


def check(models: list[dict], root: pathlib.Path = REPO) -> list[str]:
    """List what is missing or wrong in the models.

    Args:
        models: The entries of models.json.
        root: The folder the paths start from.

    Returns:
        One message per problem; empty when all is well.
    """
    bad, ids, names = [], set(), set()
    for model in models:
        mid = model.get("id", "?")
        if not re.fullmatch(r"[a-z0-9-]+", mid) or mid in ids:
            bad.append(f"{mid}: id missing, taken or not in a-z, 0-9, -")
        ids.add(mid)
        if not model.get("by"):
            bad.append(f"{mid}: by is missing")
        if not model.get("license", {}).get("name"):
            bad.append(f"{mid}: license.name is missing")
        for where, text in texts(model):
            for lang in LANGS:
                if not isinstance(text, dict) or not text.get(lang):
                    bad.append(f"{mid}: {where} has no text in {lang}")
                    continue
                try:
                    rich(text[lang])
                except ValueError as error:
                    bad.append(f"{mid}: {where}: {error}")
        if "original" not in model:
            bad.append(f"{mid}: original is missing; null for an own work")
        elif model["original"] is not None:
            for key in ("name", "author", "url"):
                if not model["original"].get(key):
                    bad.append(f"{mid}: original.{key} is missing")
            if not model.get("changes"):
                bad.append(f"{mid}: an adaptation lists its changes")
        pictures = [p.get("path", "") for p in model.get("pictures", [])]
        if not model.get("files") or not pictures:
            bad.append(f"{mid}: a model has a file and a picture")
        for path in model.get("files", []) + pictures:
            name = pathlib.PurePosixPath(path).name
            if not (root / path).is_file():
                bad.append(f"{mid}: no file {path}")
            elif path in pictures and not help_site.png_size(root / path):
                bad.append(f"{mid}: not a PNG file: {path}")
            if path not in pictures and not name.endswith(FILE_KINDS):
                bad.append(f"{mid}: not a model file: {path}")
            if name in names:
                bad.append(f"{mid}: file name taken: {name}")
            names.add(name)
    return bad


def size_text(size: int, lang: str) -> str:
    """Write a file size in MB, or in kB below 0.1MB."""
    if size < 100_000:
        return f"{max(1, round(size / 1000))}kB"
    text = f"{size / 1e6:.1f}MB"
    return text.replace(".", ",") if lang == "de" else text


def items(entries: list[str]) -> str:
    """Render a list of texts."""
    return "<ul>" + "".join(f"<li>{rich(e)}</li>" for e in entries) + "</ul>"


def figure(picture: dict, lang: str, base: str, root: pathlib.Path,
           lazy: bool) -> str:
    """Render one picture with its caption."""
    path = root / picture["path"]
    width, height = help_site.png_size(path)
    text = html.escape(picture["text"][lang])
    return (f'<figure><a href="{base}img/{path.name}">'
            f'<img src="{base}img/{path.name}" width="{width}" '
            f'height="{height}" alt="{text}"'
            + (' loading="lazy"' if lazy else "")
            + f"></a><figcaption>{text}</figcaption></figure>")


def render_model(model: dict, lang: str, root: pathlib.Path = REPO) -> str:
    """Render one model.

    Args:
        model: An entry of models.json that check() passes.
        lang: en or de.
        root: The folder the paths start from.

    Returns:
        The model's section of the page.
    """
    words = WORDS[lang]
    base = "../" if LANG_DIR[lang] else ""
    lic = f"[{model['license']['name']}]({model['license']['url'][lang]})"
    if model["original"]:
        credit = words["adapted"].format(by=model["by"], lic=lic,
                                         **model["original"])
    else:
        credit = words["own"].format(by=model["by"], lic=lic)
    first, *rest = model["pictures"]
    files = "".join(
        f'<li><a href="{base}files/{path.name}" download>'
        f"{words['download']} {path.suffix[1:].upper()} "
        f"({size_text(path.stat().st_size, lang)})</a></li>"
        for path in (root / name for name in model["files"]))
    parts = [f'<section class="model" id="{model["id"]}">',
             f"<h2>{html.escape(model['title'][lang])}</h2>",
             f"<p>{rich(credit)}</p>",
             figure(first, lang, base, root, False),
             f"<p>{rich(model['summary'][lang])}</p>",
             f'<ul class="files">{files}</ul>']
    if model.get("changes"):
        parts += [f"<h3>{html.escape(words['changes'])}</h3>",
                  items([c[lang] for c in model["changes"]])]
    if rest:
        parts.append('<div class="shots">' + "".join(
            figure(p, lang, base, root, True) for p in rest) + "</div>")
    for section in model.get("sections", []):
        parts += [f"<h3>{html.escape(section['title'][lang])}</h3>",
                  items([i[lang] for i in section["items"]])]
    return "\n".join(parts + ["</section>"])


def render_page(models: list[dict], lang: str,
                root: pathlib.Path = REPO) -> str:
    """Render the page in one language, in the frame of the web help."""
    words = WORDS[lang]
    other = "de" if lang == "en" else "en"
    base = "../" if LANG_DIR[lang] else ""
    body = "\n".join(
        [f"<h1>{html.escape(words['title'])}</h1>",
         f"<p>{html.escape(words['intro'])}</p>"]
        + [render_model(model, lang, root) for model in models]
        + ['<section class="model" id="hand-in">',
           f"<h2>{html.escape(words['hand_in'])}</h2>"]
        + [f"<p>{rich(text)}</p>" for text in words["hand_in_text"]]
        + [items(words["hand_in_items"]),
           f"<p>{rich(words['hand_in_licence'])}</p>", "</section>"])
    frame = string.Template((SITE / "page.html").read_text(encoding="utf-8"))
    return frame.substitute(
        lang=lang, other_lang=other, title=html.escape(words["name"]),
        root=base, home="index.html", name=html.escape(words["name"]),
        sites=web_nav.render("models", f"{base}../", (lang,)),
        switch_href=f"{base}{LANG_DIR[other]}index.html",
        switch=words["switch"], nav="", body=body,
        configurator=html.escape(words["configurator"]),
        repository=words["repository"],
        repository_url=help_site.REPOSITORY_URL)


def write(out: pathlib.Path, models: list[dict],
          root: pathlib.Path = REPO) -> None:
    """Write the page, its files and pictures into a folder, emptied first.

    Args:
        out: The folder; it is new, empty or written by this tool.
        models: Entries that check() passes.
        root: The folder the paths start from.

    Raises:
        SystemExit: The folder holds something else.
    """
    if out.exists():
        if not out.is_dir() or (any(out.iterdir())
                                and not (out / SENTINEL).exists()):
            sys.exit(f"{out}: exists and was not written by this tool")
        shutil.rmtree(out)
    for folder in ("de", "files", "img"):
        (out / folder).mkdir(parents=True)
    (out / SENTINEL).write_text("written by tools/contributions_site.py\n",
                                encoding="utf-8")
    (out / "style.css").write_text(
        (SITE / "help.css").read_text(encoding="utf-8") + "\n"
        + (SOURCE / "style.css").read_text(encoding="utf-8"),
        encoding="utf-8")
    for lang in LANGS:
        (out / LANG_DIR[lang] / "index.html").write_text(
            render_page(models, lang, root), encoding="utf-8")
    for model in models:
        for path in model["files"]:
            shutil.copy(root / path, out / "files")
        for picture in model["pictures"]:
            shutil.copy(root / picture["path"], out / "img")


def main(argv: list[str] | None = None) -> int:
    """Check the models and build the page.

    Args:
        argv: The arguments; sys.argv[1:] when None.

    Returns:
        0, or 1 when a model has a problem.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--out", type=pathlib.Path, default=DEFAULT_OUT,
                        help="the output folder, emptied first "
                             "(default: build/contributions)")
    parser.add_argument("--check", action="store_true",
                        help="check the models and write nothing")
    args = parser.parse_args(argv)
    models = json.loads((SOURCE / "models.json").read_text(
        encoding="utf-8"))["models"]
    bad = check(models)
    for line in bad:
        print(f"contributions/models.json: {line}")
    if bad:
        return 1
    if not args.check:
        write(args.out, models)
    print(f"{len(models)} model(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
