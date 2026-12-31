#!/usr/bin/env python3

"""Combine the Markdown syntax sections and their link definitions.

Run without arguments to read doc/language/syntax and its template and write
combined-ebnf.md, or pass a directory, --template, and --output to choose paths.
"""

from __future__ import annotations

import argparse
import itertools
import posixpath
import re
import sys
from collections.abc import Iterator
from pathlib import Path
from urllib.parse import urlsplit, urlunsplit


DEFAULT_DIRECTORY = Path(__file__).resolve().parents[1] / "doc/language/syntax"
DEFAULT_TEMPLATE = DEFAULT_DIRECTORY.with_suffix(".md.in")
PLACEHOLDER = "@EBNF@"
HEADING = re.compile(r"^ {0,3}(#{1,6})[ \t]+(.*?)[ \t]*#*[ \t]*$")
FENCE = re.compile(r"^ {0,3}(`{3,}|~{3,})")
REFERENCE = re.compile(
    r'^[ \t]{0,3}\[([^\]]+)\]:[ \t]*(<[^>]+>|\S+)'
    r'''(?:[ \t]+("[^"]*"|'[^']*'|\([^)]*\)))?[ \t]*$'''
)
MARKDOWN_TOKEN = re.compile(
    r"(?P<code>(?P<ticks>`+).*?(?P=ticks))"
    r"|(?P<link>!?\[(?P<text>[^\]\n]+)\]"
    r"(?:\((?P<destination><[^>\n]*>|[^\s)]+)(?P<title>[ \t]+(?:\"[^\"]*\"|'[^']*'|\([^)]*\)))?\)"
    r"|\[(?P<reference>[^\]\n]*)\])?)",
    re.DOTALL,
)


def normalize_label(label: str) -> str:
    return " ".join(label.split()).casefold()


def unfenced_lines(text: str) -> Iterator[tuple[str, bool]]:
    """Yield lines and whether they are outside a fenced code block."""
    fence = None
    for line in text.splitlines(keepends=True):
        match = FENCE.match(line)
        if fence is None and match:
            fence = match.group(1)
            yield line, False
        elif fence is not None:
            if re.match(rf"^ {{0,3}}{re.escape(fence[0])}{{{len(fence)},}}[ \t]*$", line.rstrip("\r\n")):
                fence = None
            yield line, False
        else:
            yield line, True


def extract_syntax(text: str) -> list[str]:
    sections: list[str] = []
    current: list[str] | None = None
    for line, outside_fence in unfenced_lines(text):
        heading = HEADING.match(line.rstrip("\r\n")) if outside_fence else None
        if heading and len(heading.group(1)) <= 2:
            if current is not None:
                sections.append("".join(current).strip("\n"))
                current = None
            if len(heading.group(1)) == 2 and heading.group(2).strip().casefold() == "syntax":
                current = []
        elif current is not None and not (outside_fence and REFERENCE.match(line.rstrip("\r\n"))):
            current.append(line)
    if current is not None:
        sections.append("".join(current).strip("\n"))
    return [section for section in sections if section.strip()]


def rebase_destination(destination: str, source: Path, output: Path) -> str:
    angled = destination.startswith("<") and destination.endswith(">")
    url = destination[1:-1] if angled else destination
    parts = urlsplit(url)
    if not parts.scheme and not parts.netloc and not parts.path.startswith("/"):
        path = parts.path or source.name
        path = posixpath.relpath(
            posixpath.join(source.parent.resolve().as_posix(), path),
            output.parent.resolve().as_posix(),
        )
        url = urlunsplit(("", "", path, parts.query, parts.fragment))
    return f"<{url}>" if angled else url


def rewrite_links(text: str, aliases: dict[str, str], source: Path, output: Path) -> str:
    def replace(match: re.Match[str]) -> str:
        if match.group("code") is not None:
            return match.group()
        destination = match.group("destination")
        if destination is not None:
            rebased = rebase_destination(destination, source, output)
            start = match.start("destination") - match.start()
            end = match.end("destination") - match.start()
            return match.group()[:start] + rebased + match.group()[end:]
        reference = match.group("reference")
        label = reference or match.group("text")
        alias = aliases.get(normalize_label(label))
        if alias is None or normalize_label(alias) == normalize_label(label):
            return match.group()
        return f'{match.group().split("]")[0]}][{alias}]'

    chunks = []
    for outside_fence, lines in itertools.groupby(unfenced_lines(text), key=lambda item: item[1]):
        chunk = "".join(line for line, _ in lines)
        chunks.append(MARKDOWN_TOKEN.sub(replace, chunk) if outside_fence else chunk)
    return "".join(chunks)


def process_directory(input_directory: Path, output_file: Path, template: str) -> None:
    files = sorted(
        path for path in input_directory.rglob("*")
        if path.is_file()
        and path.suffix.lower() in {".md", ".markdown"}
        and path.resolve() != output_file.resolve()
    )
    documents = []
    all_labels: set[str] = set()
    for path in files:
        text = path.read_text(encoding="utf-8")
        references = {}
        for line, outside_fence in unfenced_lines(text):
            match = REFERENCE.match(line.rstrip("\r\n")) if outside_fence else None
            if match:
                label, destination, title = match.groups()
                key = normalize_label(label)
                definition = (label, rebase_destination(destination, path, output_file), title)
                if key in references and references[key][1:] != definition[1:]:
                    print(f"Warning: conflicting definition for [{label}] in {path}; using the first", file=sys.stderr)
                else:
                    references.setdefault(key, definition)
                all_labels.add(key)
        documents.append((path, extract_syntax(text), references))

    definitions: dict[str, tuple[str, str | None]] = {}
    variants: dict[str, dict[tuple[str, str | None], str]] = {}
    snippets = []
    for path, sections, references in documents:
        aliases = {}
        for key, (label, destination, title) in references.items():
            value = (destination, title)
            choices = variants.setdefault(key, {})
            if value not in choices:
                alias = label
                if choices:
                    number = 2
                    while normalize_label(f"{label}--{number}") in all_labels:
                        number += 1
                    alias = f"{label}--{number}"
                all_labels.add(normalize_label(alias))
                choices[value] = alias
                definitions[alias] = value
            aliases[key] = choices[value]
        snippets.extend(rewrite_links(section, aliases, path, output_file) for section in sections)

    output = list(snippets)
    if definitions:
        output.append("\n".join(
            f"[{label}]: {destination}" + (f" {title}" if title else "")
            for label, (destination, title) in sorted(definitions.items(), key=lambda item: normalize_label(item[0]))
        ))
    output_file.write_text(template.replace(PLACEHOLDER, "\n\n".join(output)), encoding="utf-8")
    print(f"Processed {len(files)} Markdown files; extracted {len(snippets)} syntax sections and {len(definitions)} link definitions.")
    print(f"Wrote: {output_file}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", nargs="?", type=Path, default=DEFAULT_DIRECTORY,
                        help="Directory containing Markdown files (default: doc/language/syntax)")
    parser.add_argument("-o", "--output", type=Path, default=Path("combined-ebnf.md"),
                        help="Output file (default: combined-ebnf.md)")
    parser.add_argument("--template", type=Path, default=DEFAULT_TEMPLATE,
                        help="Markdown template containing @EBNF@ (default: doc/language/syntax.md.in)")
    args = parser.parse_args()
    if not args.directory.is_dir():
        parser.error(f"Not a directory: {args.directory}")
    if not args.template.is_file():
        parser.error(f"Not a template file: {args.template}")
    template = args.template.read_text(encoding="utf-8")
    if template.count(PLACEHOLDER) != 1:
        parser.error(f"Template must contain {PLACEHOLDER} exactly once: {args.template}")
    process_directory(args.directory, args.output, template)


if __name__ == "__main__":
    main()
