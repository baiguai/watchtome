#!/usr/bin/env python3
"""Harvest Scribbolyth's doc comments and inject them into devnotes.html.

Comment grammar (all harvested from files under src/):

    //!_key=value          config marker. Recognized keys:
                             coderoot=/path   where source-code nodes live
                                              (default: /src)
                             structure=/path[=dir]  a single topic node at
                                              /path whose content is an ASCII
                                              tree of `dir` (default: the
                                              source root).  Relative `dir`
                                              paths resolve against docsgen/.
                                              Entries in IGNORE_PATHS (build,
                                              build-windows, ...) are omitted.
    //[/path]              folder-only node at the (absolute) note path.
                           A leading './' makes the path relative to the
                           current file's folder under the source-code root
                           (e.g. in treeview/treeview.cpp, ./Introduction ->
                           <coderoot>/treeview/treeview.cpp/Introduction).
    /*[/path] <body> */    node at the (absolute) note path with content;
                           the last path segment is its title.  './'-relative
                           paths work here too.
    /*! <body> */          source-code doc block. Opens a *region* that stays
                           open until a /*!*/ marker (the marker is dropped
                           from the body). Its title is the first content
                           line.  Doc and sub blocks found inside the open
                           region nest under it.
    /*> <body> */          like /*! in every way (same region, same title
                           rule, nesting and attachment rules), except the
                           node is *pinned*: it keeps its source-order slot
                           instead of being alphabetized.  /*>*/ closes a
                           region, like /*!*/ does.
    //> <text>             single-line pinned doc block: the rest of the line
                           is the body, and the region it opens still needs a
                           close marker.
    /*+ <body> */          sub-note. A child of the innermost open doc
                           region in the same file. Ignored when no doc
                           region is open.
    /*!*/  (or a //! line)   Closes the innermost open doc region.  Creates
                           no node of its own.
    //>> ... //<<          Raw source snippet.  The markers sit on their own
                           lines; the code between them is appended verbatim
                           to the current documentation node (the innermost
                           open doc region; if none is open, the most recent
                           doc/sub node in the same file).
    /*| <body> */          Appends its body text to the current
                           documentation node's content (same attachment
                           rules as the //>> ... //<< snippet).
    //| <text>             Single-line append: the rest of the line is
                           appended to the current documentation node's
                           content, exactly like a one-line /*| ... */.
    !_method               Marker inside a doc comment.  Replaced with the
                           signature, method name, return type, parameters,
                           Calls and Called By link lists of the function
                           definition that immediately follows the comment
                           (left as-is when no definition follows).
    !_ctor                 Marker inside a doc comment, like !_method but for
                           a constructor definition; also lists the initializer
                           members (and qualifiers such as explicit/noexcept).

    /*!m <body> */         Shorthand doc block.  Same as `/*! <body> */` with
                           a blank line and `!_method` appended to the body,
                           so the following definition is described without
                           writing the marker line.
    /*!c <body> */         Shorthand doc block for `!_ctor`.

    Calls are matched against the other !_method/!_ctor definitions using the
    per-language call_regexes in langs/*.json, and linked by the target node's
    title (e.g. [printMessage]_Print Message_).  A call with no documented
    definition is not listed.

Within any comment body, a line containing just dashes (e.g. ----) is
expanded to an 80-character horizontal rule.  Raw code captured by
//>> ... //<< is never rewritten.

The delimiters and markers shown above are the C++ defaults: the comment
syntax, the grammar markers and the method/constructor regexes all come from
per-language JSON profiles in langs/ (see langs/cpp.json).  A profile is
selected for each source file by its extension, so a C++ .hpp and a Python
.py can be harvested side by side.  Add a langs/<lang>.json to teach the
harvester another language.

Every file that contains a /*! */ doc block produces a *folder* node named
after the file (e.g. editor/editor.cpp -> editor > editor.cpp), hanging off
the coderoot node.

The output HTML is a full rebuild: config/scribboleth.html is copied fresh,
its <title> rewritten, and the harvested tree injected into `let treeData`.
Bookmarks and the theme set (the `bookmarks`, `currentTheme` and `themes`
declarations plus the `<style id="theme_styles">` block) are carried over
from the previously generated document, when one exists, so a rebuild does
not discard them.
"""

import argparse
import bisect
import hashlib
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HERE = os.path.dirname(os.path.abspath(__file__))
LANG_DIR = os.path.join(HERE, "langs")
MAIN_CONFIG = os.path.join(HERE, "config", "main.json")

# Default project layout, overridable via config/main.json.  Relative paths
# in that file are resolved against HERE (the docsgen/ directory).
DEFAULT_SOURCE = "../src"
DEFAULT_OUTPUT = "../developers"
DEFAULT_TEMPLATE = "../config/scribboleth.html"
OUTPUT_FILENAME = "devnotes.html"

TEMPLATE = os.path.normpath(os.path.join(HERE, DEFAULT_TEMPLATE))
OUTPUT = os.path.join(HERE, DEFAULT_OUTPUT, OUTPUT_FILENAME)
SRC_ROOT = os.path.normpath(os.path.join(HERE, DEFAULT_SOURCE))
TITLE = "Scribbolyth Developer Notes"
HELP_TITLE = "DocsGen Cheatsheet"
DEFAULT_HELP_OUTPUT = "."

# Create/emit the source-code subtree nodes in alphabetical order (by title,
# case-insensitive) instead of source order.  Custom nodes (//[...] and
# /*[...] */) are never moved - they keep the order they were encountered
# in.  Toggle with --no-sort on the command line.
ALPHABETICAL = True

# Header files are mostly declarations; skipping them when looking for call
# sites keeps a declaration from being mistaken for a call.  Inline method
# bodies in headers are still parsed when they carry !_method/!_ctor.
HEADER_EXTS = {".h", ".hh", ".hpp", ".hxx", ".ipp", ".inl"}

# Entries left out of a //!_structure tree.  A bare name matches at any depth;
# an entry containing '/' matches a path relative to the walked root, and a
# leading '/' matches an absolute path.  Hidden entries and __pycache__ are
# always skipped as well.
IGNORE_PATHS = ["build", "build-windows"]

# Node-producing custom actions, placed in the tree by source-line position.
CUSTOM_KINDS = ("manual", "folder", "structure")


# ----------------------------------------------------------------------
# Language configuration
# ----------------------------------------------------------------------

class Language:
    """Comment/grammar profile for one language, loaded from langs/*.json.

    Everything that differs between languages lives here: which comment
    delimiters to scan, which marker characters open the doc/sub/folder/etc
    regions, and how to recognise and describe a following method or
    constructor.  harvest.py owns only the generic engine; adding a language
    means adding a langs/<name>.json file (and, when the C-like signature
    parser does not fit, a parser branch keyed by "callable.parser").
    """

    def __init__(self, data, source):
        self.source = source
        self.name = data.get("name", os.path.basename(source))
        self.extensions = tuple(e.lower() for e in data.get("extensions", []))
        self.line_comment = data.get("line_comment")
        block = data.get("block_comment") or {}
        self.block_open = block.get("open")
        self.block_close = block.get("close")
        if not (self.block_open and self.block_close):
            self.block_open = self.block_close = None
        self.string_delimiters = set(data.get("string_delimiters", []))
        self.config_prefix = data.get("config_prefix", "!_")
        self.line_markers = data.get("line_markers", {})
        self.block_markers = data.get("block_markers", {})

        call = data.get("callable", {})
        self.callable_parser = call.get("parser", "c_like")
        self.method_token = call.get("method_token", "!_method")
        self.ctor_token = call.get("ctor_token", "!_ctor")
        # Block-doc shorthand letters, e.g. {"m": "!_method"}: a comment that
        # begins `/*!m ...` is treated as the remaining text followed by a
        # blank line and the mapped marker.
        self.shorthands = dict(call.get("shorthands", {}))
        # Line-comment shorthand prefix, e.g. "@" makes `#@m title` behave like
        # a doc region that auto-describes the following definition.  Defaults
        # to the config prefix's first character when available.
        self.line_shorthand_prefix = call.get(
            "line_shorthand_prefix",
            self.config_prefix[0] if self.config_prefix else "")
        self.method_mark_re = re.compile(
            call.get("method_regex",
                     r"^[ \t]*%s[ \t]*$" % re.escape(self.method_token)), re.M)
        self.ctor_mark_re = re.compile(
            call.get("ctor_regex",
                     r"^[ \t]*%s[ \t]*$" % re.escape(self.ctor_token)), re.M)
        self.param_open = call.get("param_open", "(")
        self.param_close = call.get("param_close", ")")
        self.terminators = set(call.get("terminators", ["{", ";"]))
        self.definition_terminators = set(call.get("definition_terminators", ["{"]))
        self.operator_re = re.compile(call.get("operator_regex", r"\boperator\b"))
        self.name_re = re.compile(call.get("name_regex",
                                           r"[A-Za-z_~][A-Za-z0-9_]*\s*$"))
        self.param_name_re = re.compile(
            call.get("param_name_regex", r"[A-Za-z_][A-Za-z0-9_]*\s*$"))
        self.split_open = set(call.get("split_open", "<(["))
        self.split_close = set(call.get("split_close", ">)]"))
        configured_calls = call.get("call_regexes", {})
        self.call_regexes = {
            "any": list(configured_calls.get("any", [
                r"(?<![A-Za-z0-9_]){name}(?![A-Za-z0-9_])\s*\(",
                r"(?<![A-Za-z0-9_]){name}(?![A-Za-z0-9_])\s*(?=[,;)])",
            ])),
            "ctor": list(configured_calls.get("ctor", [
                r"(?<![A-Za-z0-9_])make_(?:shared|unique)\s*<\s*{name}\s*>",
                r"(?<![A-Za-z0-9_])Make\s*<\s*{name}\s*>",
                r"(?<![A-Za-z0-9_]){name}\s+[A-Za-z_][A-Za-z0-9_]*\s*\(",
            ])),
        }

        anchor = data.get("anchor", {})
        self.anchor_re = (re.compile(anchor["regex"])
                          if anchor.get("enabled") and anchor.get("regex") else None)

        self.config_re = re.compile(
            "^" + re.escape(self.config_prefix)
            + r"\s*([A-Za-z0-9_]+)(?:\s*=\s*(.*))?$")


def load_languages(lang_dir):
    """Read every langs/*.json into a Language (sorted by file name)."""
    langs = []
    if not os.path.isdir(lang_dir):
        return langs
    for fn in sorted(os.listdir(lang_dir)):
        if not fn.lower().endswith(".json"):
            continue
        path = os.path.join(lang_dir, fn)
        with open(path, "r", encoding="utf-8") as f:
            langs.append(Language(json.load(f), path))
    return langs


def extension_map(langs):
    """Map each configured extension (lower-case, with dot) to its Language."""
    ext_map = {}
    for lang in langs:
        for ext in lang.extensions:
            if ext in ext_map and ext_map[ext] is not lang:
                print("! Warning: extension %s claimed by both %s and %s; "
                      "keeping %s" % (ext, ext_map[ext].name, lang.name,
                                      ext_map[ext].name), file=sys.stderr)
                continue
            ext_map[ext] = lang
    return ext_map


def load_settings(path):
    """Read config/main.json (project source/output/template paths)."""
    if not os.path.isfile(path):
        return {}
    with open(path, "r", encoding="utf-8") as f:
        return json.load(f)


def resolve_path(base, path):
    """Make `path` absolute; relative paths are resolved against `base`."""
    return path if os.path.isabs(path) else os.path.normpath(os.path.join(base, path))


# ----------------------------------------------------------------------
# Comment scanning
# ----------------------------------------------------------------------

def matching_paren(sig, open_, open_ch="(", close_ch=")"):
    depth = 0
    for i in range(open_, len(sig)):
        c = sig[i]
        if c == open_ch:
            depth += 1
        elif c == close_ch:
            depth -= 1
            if depth == 0:
                return i
    return -1


def param_parens(sig, lang):
    """The parameter list is the one whose closing ')' is the signature's
    last top-level ')'.  Backtrack from it to its matching '('.  Returns
    (open_pos, close_pos) or (-1, -1)."""
    close_ = sig.rfind(lang.param_close)
    if close_ == -1:
        return -1, -1
    depth = 0
    for i in range(close_, -1, -1):
        c = sig[i]
        if c == lang.param_close:
            depth += 1
        elif c == lang.param_open:
            depth -= 1
            if depth == 0:
                return i, close_
    return -1, -1


def extract_signature_python(src, pos, lang):
    """Scan src[pos:] for the first 'def'/'class' line, skipping blank,
    comment and decorator lines, and return (signature, True) up to the
    trailing ':'.  Used when callable.parser == 'python'."""
    n = len(src)
    i = pos
    while i < n:
        line_end = src.find("\n", i)
        if line_end == -1:
            line_end = n
        stripped = src[i:line_end].strip()
        if not stripped or stripped.startswith("#") or stripped.startswith("@"):
            i = line_end + 1
            continue
        if not re.match(r"(async\s+def|def|class)\b", stripped):
            return None
        buf = []
        depth = 0
        j = i
        while j < n:
            c = src[j]
            if c in "([{":
                depth += 1
            elif c in ")]}":
                depth = max(0, depth - 1)
            elif c == ":" and depth == 0:
                break
            if c != "\n":
                buf.append(c)
            j += 1
        return " ".join("".join(buf).split()), True
    return None


def extract_signature(src, pos, lang):
    """Scan src[pos:] for a function/method declaration right after a doc
    comment.  Whitespace and comments are skipped; scanning stops at the
    first definition/statement terminator (see lang.terminators) at
    parenthesis-depth 0.  Returns
        (signature_text, is_definition)
    with signature_text whitespace-collapsed, or None when no signature
    is found before the end of the file."""
    if lang.callable_parser == "python":
        return extract_signature_python(src, pos, lang)
    n = len(src)
    i = pos
    depth = 0
    buf = []
    open_ch, close_ch = lang.param_open, lang.param_close
    while i < n:
        if lang.line_comment and src.startswith(lang.line_comment, i):
            j = src.find("\n", i)
            i = n if j == -1 else j
            buf.append(" ")
            continue
        if lang.block_open and src.startswith(lang.block_open, i):
            j = src.find(lang.block_close, i + len(lang.block_open))
            i = n if j == -1 else j + len(lang.block_close)
            buf.append(" ")
            continue
        c = src[i]
        if c in lang.string_delimiters:
            q = c
            i += 1
            while i < n:
                if src[i] == "\\":
                    i += 2
                    continue
                if src[i] == q:
                    i += 1
                    break
                i += 1
            buf.append(" ")
            continue
        if c == open_ch:
            depth += 1
        elif c == close_ch:
            depth = max(0, depth - 1)
        elif c in lang.terminators and depth == 0:
            return (" ".join("".join(buf).split()),
                    c in lang.definition_terminators)
        buf.append(c)
        i += 1
    return None


def split_top_level(text, lang):
    """Split text on commas that are not nested inside the language's
    bracket pairs ((), [], <> for C++)."""
    parts, depth, cur = [], 0, []
    for ch in text:
        if ch in lang.split_open:
            depth += 1
        elif ch in lang.split_close:
            depth = max(0, depth - 1)
        if ch == "," and depth == 0:
            parts.append("".join(cur).strip())
            cur = []
        else:
            cur.append(ch)
    if cur:
        parts.append("".join(cur).strip())
    return parts


def describe_signature_python(sig, lang):
    """Break a collapsed Python def/class signature into
    (name, returns, params, tail)."""
    m = re.match(r"(?:async\s+)?(def|class)\s+([A-Za-z_][A-Za-z0-9_]*)", sig)
    if m is None:
        return None
    keyword, name = m.group(1), m.group(2)
    rest = sig[m.end():].strip()
    if keyword == "class":
        return name, "class", [], rest
    params = []
    tail = rest
    open_ = rest.find("(")
    if open_ != -1:
        close_ = matching_paren(rest, open_, "(", ")")
        if close_ != -1:
            param_text = rest[open_ + 1:close_].strip()
            tail = rest[close_ + 1:].strip()
            for p in split_top_level(param_text, lang):
                p = p.strip()
                if not p:
                    continue
                if "=" in p:
                    p = p.split("=", 1)[0].strip()
                if ":" in p:
                    nm, ty = p.split(":", 1)
                    params.append((ty.strip(), nm.strip()))
                else:
                    params.append(("", p))
    returns = ""
    if "->" in tail:
        returns = tail.split("->", 1)[1].strip()
        tail = ""
    return name, returns, params, tail


def describe_signature(sig, lang, ctor=False):
    """Break a collapsed signature into (name, returns, params, tail) or
    return None when it does not look like a function/method."""
    if lang.callable_parser == "python":
        return describe_signature_python(sig, lang)
    if ctor:
        open_ = sig.find(lang.param_open)
        close_ = (matching_paren(sig, open_, lang.param_open, lang.param_close)
                  if open_ != -1 else -1)
    else:
        open_, close_ = param_parens(sig, lang)
    if open_ == -1 or close_ == -1:
        return None
    decl = sig[:open_].strip()
    param_text = sig[open_ + 1:close_].strip()
    quals = sig[close_ + 1:].strip()
    returns = decl
    name = None
    op = lang.operator_re.search(decl)
    if op:
        name = decl[op.start():].strip()
        returns = decl[:op.start()].strip()
    else:
        m = lang.name_re.search(decl)
        if m:
            name = m.group(0).strip()
            returns = decl[:m.start()].strip()
            if returns.endswith("::"):
                returns = returns[:-2].strip()
    params = []
    if param_text:
        for p in split_top_level(param_text, lang):
            p = p.strip()
            if not p:
                continue
            if "=" in p:
                p = p.split("=", 1)[0].strip()
            pm = lang.param_name_re.search(p)
            if pm:
                nm = pm.group(0).strip()
                ty = p[:pm.start()].strip()
                params.append((ty, nm) if ty else (nm, ""))
    return name, returns, params, quals


def member_inits(tail, lang):
    """Split a constructor tail `: a(x), b({...})` into init-list members.
    Returns (members, qualifiers).  A qualifier prefix (e.g. `noexcept : ...`)
    is peeled off before the ':'."""
    t = tail.strip()
    colon = t.find(":")
    if colon == -1:
        return [], t
    quals = t[:colon].strip()
    members = [p.strip() for p in split_top_level(t[colon + 1:], lang)
               if p.strip()]
    return members, quals


def render_members(members):
    """Render ctor initializers as an aligned `name  args` column."""
    rows = []
    for m in members:
        o = m.find("(")
        if o != -1 and m.endswith(")"):
            rows.append((m[:o].strip(), m[o + 1:-1].strip()))
        else:
            rows.append((m, ""))
    w = max(len(a) for a, b in rows)
    out = []
    for a, b in rows:
        out.append("    " + a.ljust(w + 1) + b if b else "    " + a)
    return out


def _content_base(body):
    """Leading-whitespace count of the first content line, measured the same
    way deindent will measure it (i.e. after the doc/sub marker char)."""
    txt = body
    lead = len(txt) - len(txt.lstrip(" \t"))
    if txt[lead:lead + 1] in ("!", "+"):
        txt = txt[lead + 1:]
    for ln in txt.split("\n"):
        t = ln.lstrip(" \t")
        if t:
            return len(ln) - len(t)
    return 0


CALLER_PLACEHOLDER = "\x01__scribbolyth_callers__\x01"
CALLS_PLACEHOLDER = "\x01__scribbolyth_calls__\x01"


def matching_brace(src, open_pos, lang):
    """Return the index of the '}' matching the '{' at open_pos, skipping
    strings and comments.  Falls back to the last character in the file."""
    n = len(src)
    depth = 0
    i = open_pos
    while i < n:
        if lang.line_comment and src.startswith(lang.line_comment, i):
            j = src.find("\n", i)
            i = n if j == -1 else j
            continue
        if lang.block_open and src.startswith(lang.block_open, i):
            j = src.find(lang.block_close, i + len(lang.block_open))
            i = n if j == -1 else j + len(lang.block_close)
            continue
        c = src[i]
        if c in lang.string_delimiters:
            q = c
            i += 1
            while i < n:
                if src[i] == "\\":
                    i += 2
                    continue
                if src[i] == q:
                    i += 1
                    break
                i += 1
            continue
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return n - 1


def extract_definition(src, pos, lang):
    """Like extract_signature, but also reports where the definition lives.

    Returns a dict with signature/is_definition plus start (first signature
    character), body_open/body_end (the braces of a definition body) and
    end (the terminator position), or None when no signature is found."""
    if lang.callable_parser == "python":
        found = extract_signature_python(src, pos, lang)
        if not found:
            return None
        return {"signature": found[0], "is_definition": found[1],
                "start": pos, "body_open": None, "body_end": None, "end": None}
    n = len(src)
    i = pos
    depth = 0
    buf = []
    start = None
    open_ch, close_ch = lang.param_open, lang.param_close
    while i < n:
        if lang.line_comment and src.startswith(lang.line_comment, i):
            j = src.find("\n", i)
            i = n if j == -1 else j
            buf.append(" ")
            continue
        if lang.block_open and src.startswith(lang.block_open, i):
            j = src.find(lang.block_close, i + len(lang.block_open))
            i = n if j == -1 else j + len(lang.block_close)
            buf.append(" ")
            continue
        c = src[i]
        if c in lang.string_delimiters:
            q = c
            i += 1
            while i < n:
                if src[i] == "\\":
                    i += 2
                    continue
                if src[i] == q:
                    i += 1
                    break
                i += 1
            buf.append(" ")
            continue
        if start is None and not c.isspace():
            start = i
        if c == open_ch:
            depth += 1
        elif c == close_ch:
            depth = max(0, depth - 1)
        elif c in lang.terminators and depth == 0:
            is_def = c in lang.definition_terminators
            body_open = i if is_def and c == "{" else None
            return {
                "signature": " ".join("".join(buf).split()),
                "is_definition": is_def,
                "start": pos if start is None else start,
                "body_open": body_open,
                "body_end": (matching_brace(src, body_open, lang)
                             if body_open is not None else None),
                "end": i,
            }
        buf.append(c)
        i += 1
    return None


def expand_shorthand(body, lang):
    """Expand a `/*!m ...` / `/*!c ...` doc-comment shorthand.

    When the text just after the block doc marker starts with a configured
    shorthand letter (and that letter is not the start of a word), drop the
    letter and append a blank line plus the mapped marker.  The result then
    flows through callable_description() exactly as if the marker had been
    written on its own line at the end of the comment."""
    doc = lang.block_markers.get("doc")
    if not doc or not lang.shorthands or not body.startswith(doc):
        return body
    rest = body[len(doc):]
    for letter, token in lang.shorthands.items():
        if not rest.startswith(letter):
            continue
        after = rest[len(letter):]
        if after and (after[0].isalnum() or after[0] == "_"):
            continue
        return doc + after.rstrip() + "\n\n" + token
    return body


def callable_description(src, code_pos, body, lang):
    """Replace a method/constructor marker line (see lang.method_mark_re /
    ctor_mark_re) in a comment body with a description of the
    function/constructor definition immediately following the comment.
    Leaves the marker untouched when no definition follows.

    Returns (new_body, info); info describes the definition (for the caller
    pass) or is None when nothing was inserted."""
    kinds = [("ctor", lang.ctor_mark_re) if rx is lang.ctor_mark_re
             else ("method", rx)
             for rx in (lang.ctor_mark_re, lang.method_mark_re) if rx.search(body)]
    if not kinds:
        return body, None
    found = extract_definition(src, code_pos, lang)
    if not found or not found["is_definition"]:
        return body, None
    kind, rx = kinds[0]
    described = describe_signature(found["signature"], lang, ctor=kind == "ctor")
    if described is None:
        return body, None
    name, returns, params, tail = described
    lines = ["Signature: " + found["signature"]]
    if kind == "ctor":
        members, quals = member_inits(tail, lang)
        specs = [returns] if returns in ("explicit", "inline") else []
        if specs:
            quals = " ".join(specs + ([quals] if quals else []))
        lines.append("Constructor: " + (name or "?"))
        if quals:
            lines.append("Qualifiers: " + quals)
    else:
        members, quals = [], tail
        lines.append("Method: " + (name or "?"))
        if returns:
            lines.append("Returns: " + returns)
        if quals:
            lines.append("Qualifiers: " + quals)
    if params:
        width = max([len(nm) for ty, nm in params if nm] or [0])
        lines.append("Parameters:")
        for ty, nm in params:
            pad = nm.ljust(width + 1) if nm else " " * (width + 1)
            lines.append("    " + pad + ty)
    if kind == "ctor" and members:
        lines.append("Initializers:")
        lines.extend(render_members(members))
    lines.append(CALLS_PLACEHOLDER)
    lines.append(CALLER_PLACEHOLDER)
    base = _content_base(body)
    ind = " " * base
    # The body is de-indented later by base, so pad every inserted line by
    # base: the inner indents then survive in the final content.
    body = kinds[0][1].sub(
        lambda m: "\n".join(ind + ln if ln else "" for ln in lines), body)
    info = {
        "kind": kind,
        "name": name,
        "signature": found["signature"],
        "is_definition": found["is_definition"],
        "start": found["start"],
        "body_open": found["body_open"],
        "body_end": found["body_end"],
    }
    return body, info


def scan_file(path, lang):
    """Return source comments/segments as (kind, body, line, meta) in source
    order.

    kind is "line" for a single line comment, "block" for a delimited block
    comment, or "code" for raw source captured between the configured raw
    markers (e.g. `//>>` ... `//<<`).  Body excludes the comment delimiters.
    String literals are skipped so comment text inside them is not mistaken
    for a comment.  Delimiters and markers come from `lang`.  meta is the
    method/constructor description for a block that carried !_method/!_ctor,
    else None.
    """
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        src = f.read()

    items = []
    i, n = 0, len(src)
    line = 1
    lc = lang.line_comment
    bo, bc = lang.block_open, lang.block_close
    lm = lang.line_markers
    raw_open = lm.get("raw_open")
    raw_close = (lc + lm["raw_close"]) if (lc and lm.get("raw_close")) else None
    while i < n:
        c = src[i]
        if c in lang.string_delimiters:
            quote = c
            i += 1
            while i < n:
                if src[i] == "\\":
                    line += src.count("\n", i, i + 2)
                    i += 2
                    continue
                if src[i] == quote:
                    i += 1
                    break
                if src[i] == "\n":
                    line += 1
                i += 1
            continue
        if lc and src.startswith(lc, i):
            end = src.find("\n", i)
            if end == -1:
                end = n
            body = src[i + len(lc):end]
            stripped = body.strip()
            if raw_open and stripped == raw_open:
                # Capture raw source until a raw-close line (both markers
                # sit on their own lines); the captured text lands in the
                # current documentation node as a code snippet.
                j = end + 1
                line += 1
                seg = []
                while j < n:
                    lf = src.find("\n", j)
                    if lf == -1:
                        lf = n
                    if raw_close and src[j:lf].strip().startswith(raw_close):
                        items.append(("code", "\n".join(seg), line, None))
                        line += 1
                        i = n if lf == n else lf + 1
                        break
                    seg.append(src[j:lf].rstrip())
                    line += 1
                    j = n if lf == n else lf + 1
                else:
                    items.append(("code", "\n".join(seg), line, None))
                    i = n
                continue
            # Line shorthand: e.g. `#@m title` -> doc region whose body is the
            # title plus the mapped callable marker (like /*!m for blocks).
            # Following #| lines are absorbed as the body (until #~ / non-#|),
            # giving Python the same <start>...body...#~ shape as block regions.
            prefix = lang.line_shorthand_prefix
            if prefix and lang.shorthands and stripped.startswith(prefix):
                shorthand_hit = False
                for letter, token in lang.shorthands.items():
                    if not stripped.startswith(prefix + letter):
                        continue
                    after = stripped[len(prefix) + len(letter):]
                    if after and not after[0].isspace():
                        continue
                    title = after.strip()
                    body_parts = [title] if title else []
                    j = end + 1
                    line_end2 = end
                    while j < n:
                        lf = src.find("\n", j)
                        if lf == -1:
                            lf = n
                        if not src.startswith(lc, j):
                            break
                        nxt = src[j + len(lc):lf].strip()
                        close_m = lm.get("close")
                        am = lm.get("append")
                        if close_m and nxt == close_m:
                            break
                        if am and nxt.startswith(am):
                            body_parts.append(nxt[len(am):])
                            line += 1
                            line_end2 = lf
                            j = n if lf == n else lf + 1
                            continue
                        break
                    body = "\n".join(body_parts)
                    body = (body + "\n\n" + token) if body else token
                    new_body, meta = callable_description(src, line_end2, body, lang)
                    items.append(("line_doc", new_body, line, meta))
                    shorthand_hit = True
                    i = line_end2
                    break
                if shorthand_hit:
                    continue

            # A line comment that is itself a method/ctor marker (e.g. Python's
            # `#@_method`) describes the definition that follows it.
            if (lang.method_mark_re.search(stripped)
                    or lang.ctor_mark_re.search(stripped)):
                new_body, meta = callable_description(
                    src, end, stripped, lang)
                if meta is not None:
                    items.append(("callable", new_body, line, meta))
                    i = end
                    continue
            items.append(("line", body, line, None))
            i = end
            continue
        if bo and src.startswith(bo, i):
            start_line = line
            end = src.find(bc, i + len(bo))
            if end == -1:
                items.append(("block", src[i + len(bo):], start_line, None))
                line += src.count("\n", i, n)
                i = n
            else:
                body = expand_shorthand(src[i + len(bo):end], lang)
                body, meta = callable_description(
                    src, end + len(bc), body, lang)
                items.append(("block", body, start_line, meta))
                line += src.count("\n", i, end + len(bc))
                i = end + len(bc)
            continue
        if c == "\n":
            line += 1
        i += 1
    return items


def _emit_marked(actions, action, marker, text, line,
                 close_marker=None, empty_closes=False, meta=None):
    """If `text` starts with `marker`, record the matching action and return
    True.  `close_marker + marker` (e.g. `/*!`) is stripped as an explicit
    "stop harvesting here" token.  A doc/docseq marker with an empty body
    becomes a docclose when `empty_closes` (block comments), otherwise the
    empty marker line is simply ignored (line comments)."""
    if not marker or not text.startswith(marker):
        return False
    rest = text[len(marker):]
    if close_marker:
        rest = strip_marker(rest, close_marker + marker)
    if not rest.strip():
        if empty_closes and action in ("doc", "docseq"):
            actions.append({"kind": "docclose", "line": line})
        return True
    act = {"kind": action, "body": rest, "line": line}
    if meta is not None:
        act["callable"] = meta
    actions.append(act)
    return True


def classify(items, lang):
    """Turn raw comments into structured actions.

    Actions are dicts with a "kind" and the source "line":
        config {key, value}   from the configured config marker
        folder {path}         from a line folder marker
        manual {path, body}   from a block manual marker
        doc    {body}         doc block (opens a region)
        docseq {body}         pinned doc block (same as doc, but pinned
                                        in source order)
        docclose              closes the innermost open region
        sub    {body}         sub-note of the innermost open region
        code   {body}         raw source snippet
        append {body}         appended to the current documentation node
        callable {body}       standalone method/ctor marker describing the
                                        definition that follows it
    Doc/sub/code/append nesting is resolved by the builder using a region
    stack.
    """
    actions = []
    lm = lang.line_markers
    bm = lang.block_markers
    pending_folder = None
    for kind, body, line, meta in items:
        # A folder/topic line comment (e.g. #[/Intro]) may be followed by
        # append-marker line comments (#| ...) which become its body, until a
        # close marker (#~) ends the topic.  This gives Python a line-comment
        # equivalent of C++ block manual nodes: <start> ... #| body ... #~.
        if pending_folder is not None:
            attached = False
            if kind == "line":
                text = body.strip()
                close = lm.get("close")
                if close and text == close:
                    pending_folder = None
                    continue
                am = lm.get("append")
                if am and text.startswith(am):
                    rest = text[len(am):]
                    prev = pending_folder.get("body", "")
                    pending_folder["body"] = (prev + "\n" + rest) if prev else rest
                    attached = True
            if attached:
                continue
            pending_folder = None
        if kind == "code":
            actions.append({"kind": "code", "body": body, "line": line})
            continue
        if kind == "callable":
            action = {"kind": "callable", "body": body, "line": line}
            if meta is not None:
                action["callable"] = meta
            actions.append(action)
            continue
        if kind == "line_doc":
            action = {"kind": "doc", "body": body, "line": line}
            if meta is not None:
                action["callable"] = meta
            actions.append(action)
            continue
        if kind == "line":
            text = body.strip()
            m = lang.config_re.match(text)
            if m:
                actions.append({"kind": "config", "key": m.group(1),
                                "value": (m.group(2) or "").strip(),
                                "line": line})
                continue
            close = lm.get("close")
            if close and text == close:
                actions.append({"kind": "docclose", "line": line})
                continue
            folder = lm.get("folder")
            if folder and body.startswith(folder):
                rest = body[len(folder):]
                end = rest.find("]")
                if end != -1:
                    act = {"kind": "folder",
                           "path": rest[:end].strip(),
                           "line": line}
                    actions.append(act)
                    pending_folder = act
                continue
            if _emit_marked(actions, "doc", lm.get("doc"), text, line):
                continue
            if _emit_marked(actions, "docseq", lm.get("pinned"), text, line):
                continue
            if _emit_marked(actions, "sub", lm.get("sub"), text, line):
                continue
            if _emit_marked(actions, "append", lm.get("append"), text, line):
                continue
            continue

        # block comment
        if _emit_marked(actions, "doc", bm.get("doc"), body, line,
                        lang.block_open, empty_closes=True, meta=meta):
            continue
        if _emit_marked(actions, "docseq", bm.get("pinned"), body, line,
                        lang.block_open, empty_closes=True, meta=meta):
            continue
        if _emit_marked(actions, "sub", bm.get("sub"), body, line,
                        lang.block_open, meta=meta):
            continue
        if _emit_marked(actions, "append", bm.get("append"), body, line,
                        meta=meta):
            continue
        manual = bm.get("manual")
        if manual and body.startswith(manual):
            end = body.find("]")
            if end != -1:
                actions.append({"kind": "manual",
                                "path": body[len(manual):end].strip(),
                                "body": body[end + 1:],
                                "line": line})
    return actions


# ----------------------------------------------------------------------
# Content shaping
# ----------------------------------------------------------------------

def strip_marker(text, marker):
    """Drop an explicit end marker (/*!*/ or /*+*/ borders).

    In C the whole block is terminated by the final */, so the body of
    `/*! ... /*!*/` is `! ... /*!` — the trailing /*! is just the explicit
    "stop harvesting here" token and must not become content.
    """
    trimmed = text.rstrip()
    if trimmed.endswith(marker):
        return trimmed[:-len(marker)]
    return text

def deindent(raw):
    """Strip the first content line's indentation from every line.

    Leading/trailing blank lines are dropped and trailing spaces trimmed,
    so extra indentation used for readability in future lines is preserved.
    """
    lines = raw.split("\n")
    i = 0
    while i < len(lines) and lines[i].strip() == "":
        i += 1
    lines = lines[i:]
    while lines and lines[-1].strip() == "":
        lines.pop()
    if not lines:
        return ""
    base = lines[0]
    n = len(base) - len(base.lstrip(" \t"))
    out = []
    for ln in lines:
        k = 0
        while k < n and k < len(ln) and ln[k] in " \t":
            k += 1
        out.append(ln[k:])
    return "\n".join(out)


DASH_RULE_RE = re.compile(r"^[ \t]*-{3,}[ \t]*$")


def expand_rules(text):
    """Rewrite a line of just dashes (e.g. ----) as a full-width (80-char)
    horizontal rule."""
    out = []
    for ln in text.split("\n"):
        if DASH_RULE_RE.match(ln):
            out.append("-" * 80)
        else:
            out.append(ln)
    return "\n".join(out)


def doc_text(raw):
    """Shaped content for a doc-comment body (deindented + rule expansion)."""
    return expand_rules(deindent(raw))


def first_line(text):
    """First non-empty, trimmed line (mirrors the app's title sync)."""
    for line in text.split("\n"):
        t = line.strip()
        if t:
            return t[:80]
    return ""


# ----------------------------------------------------------------------
# Tree
# ----------------------------------------------------------------------

class Tree:
    def __init__(self):
        self.children = []
        self.by_path = {}
        self._ids = {}

    def _node_id(self, key):
        h = hashlib.sha1(("scribbolyth:" + key).encode("utf-8")).hexdigest()
        while h[:8] in self._ids and self._ids[h[:8]] != key:
            h = hashlib.sha1((h + "x").encode("utf-8")).hexdigest()
        self._ids[h[:8]] = key
        return h[:8]

    def ensure(self, parts):
        """Return the node for an absolute '/' path, creating folders as
        needed.  parts is a tuple of node titles."""
        node = None
        for i in range(len(parts)):
            key = tuple(parts[:i + 1])
            if key not in self.by_path:
                n = {"id": self._node_id("/" + "/".join(key)),
                     "title": parts[i],
                     "content": "",
                     "children": [],
                     "expanded": False}
                self.by_path[key] = n
                if i == 0:
                    self.children.append(n)
                else:
                    self.by_path[key[:-1]]["children"].append(n)
            node = self.by_path[key]
        return node


def split_path(path):
    """'/Source Code' -> ('Source Code',);  '' -> ()."""
    return tuple(s.strip() for s in path.split("/") if s.strip())


def parse_structure_value(value):
    """Split a `structure` marker value into (note_path, traverse_dir).

    `'/Project Structure'` uses the source root; an optional `=dir` suffix
    overrides the directory to walk (e.g. '/Project Structure=../')."""
    if "=" in value:
        note, directory = value.split("=", 1)
        return note.strip(), directory.strip()
    return value.strip(), None


def directory_tree(root):
    """Render `root` as a text tree, one node per line.

    Directories sort ahead of files, each group case-insensitively.  Hidden
    entries, __pycache__ and entries listed in IGNORE_PATHS are skipped.
    Symlinked directories are not descended into.
    """
    root = os.path.normpath(root)
    if not os.path.isdir(root):
        return "(directory not found: %s)" % root
    lines = [os.path.basename(root) + "/"]

    def ignored(name, rel, full):
        if name.startswith(".") or name == "__pycache__":
            return True
        rel_posix = rel.replace(os.sep, "/")
        full_posix = full.replace(os.sep, "/")
        for entry in IGNORE_PATHS:
            pattern = entry.strip().replace("\\", "/")
            if not pattern:
                continue
            if pattern.startswith("/"):
                if full_posix == pattern.rstrip("/"):
                    return True
            elif name == pattern.strip("/") or rel_posix == pattern.strip("/"):
                return True
        return False

    def children_of(directory, rel_dir):
        try:
            names = sorted(os.listdir(directory), key=str.lower)
        except OSError:
            return []
        children = []
        for name in names:
            full = os.path.join(directory, name)
            rel = rel_dir + "/" + name if rel_dir else name
            if ignored(name, rel, full):
                continue
            if os.path.isdir(full) and not os.path.islink(full):
                children.append((name, True))
            elif os.path.isfile(full) or os.path.islink(full):
                children.append((name, False))
        return children

    def walk(directory, rel_dir, prefix):
        children = children_of(directory, rel_dir)
        for index, (name, is_dir) in enumerate(children):
            last = index == len(children) - 1
            lines.append(prefix + ("`-- " if last else "|-- ")
                         + name + ("/" if is_dir else ""))
            if is_dir:
                rel = rel_dir + "/" + name if rel_dir else name
                walk(os.path.join(directory, name), rel,
                     prefix + ("    " if last else "|   "))

    walk(root, "", "")
    return "\n".join(lines)


def find_anchor(src_files):
    """Return (rel_path, line) of the entry-point file, or (None, None).

    src_files is a list of (path, lang) pairs; only languages whose config
    enables an anchor (lang.anchor_re) participate."""
    for path, lang in src_files:
        if lang.anchor_re is None:
            continue
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            src = f.read()
        m = lang.anchor_re.search(src)
        if m:
            rel = os.path.relpath(path, SRC_ROOT).replace(os.sep, "/")
            return rel, src.count("\n", 0, m.start()) + 1
    return None, None


def build_tree(file_actions, coderoot, anchor_rel=None, anchor_line=None,
               coderoot_rel=None, coderoot_line=None):
    tree = Tree()
    coderoot_parts = split_path(coderoot)
    made_source_node = False

    def apply_custom(a, file_parts):
        p = a["path"].strip()
        if p.startswith("./"):
            # A './'-prefixed path is relative to the current file's node
            # under the source-code root (e.g. ./Introduction lands on
            # <coderoot>/treeview/treeview.cpp/Introduction).
            parts = coderoot_parts + file_parts + split_path(p[2:])
        else:
            parts = split_path(p)
        node = tree.ensure(parts)
        # Mark the custom node itself so the alphabetical source sort
        # leaves it at its encountered position.  Ancestor folders are
        # regular source/file folders and must stay sortable.
        node["pinned"] = True
        if a["kind"] == "manual":
            node["content"] = doc_text(a["body"])
        elif a["kind"] == "structure":
            node["content"] = a["body"]
        elif a["kind"] == "folder":
            if a.get("body"):
                node["content"] = doc_text(a["body"])

    # Phase 0: custom nodes in the coderoot file written before the
    # coderoot config comment lead everything, so they sit in front of the
    # source-code root no matter which file's relative custom node would
    # otherwise create that root first.
    if coderoot_rel is not None and coderoot_line is not None:
        for rel, actions in file_actions:
            if rel != coderoot_rel:
                continue
            file_parts = tuple(rel.split("/"))
            for a in actions:
                if a["kind"] not in CUSTOM_KINDS:
                    continue
                if a.get("line", 1) >= coderoot_line:
                    continue
                apply_custom(a, file_parts)

    # Phase 1: custom nodes defined before the anchor (`int main`) in the
    # anchor file lead the tree.
    for rel, actions in file_actions:
        file_parts = tuple(rel.split("/"))
        led_anchor = rel == anchor_rel and anchor_line is not None
        led_coderoot = (rel == coderoot_rel and coderoot_line is not None)
        for a in actions:
            if a["kind"] not in CUSTOM_KINDS:
                continue
            if led_coderoot and a.get("line", 1) < coderoot_line:
                continue
            if not led_anchor or a.get("line", 1) >= anchor_line:
                continue
            apply_custom(a, file_parts)

    # Phase 2: source-code nodes (coderoot + per-file folders + doc blocks).
    # Doc regions nest: a /*! opens a region that stays open until the next
    # /*!*/ , so /*! and /*+ blocks inside it become children.  Raw code
    # captured with //>> ... //<< is appended to the current doc node.
    for rel, actions in file_actions:
        file_parts = tuple(rel.split("/"))
        stack = []
        last = None
        ev = 0
        for a in actions:
            if a["kind"] in ("code", "append"):
                body = (deindent(a["body"]) if a["kind"] == "code"
                        else expand_rules(deindent(a["body"])))
                if not body:
                    continue
                current = stack[-1] if stack else last
                if current is not None:
                    current["content"] = (current["content"] + "\n\n" if current["content"] else "") + body
                continue
            if a["kind"] == "callable":
                # Standalone marker comment (e.g. Python's `#@_method`): build
                # a doc node for the following definition and leave it open so
                # adjacent append/code comments attach to it.
                if not made_source_node:
                    tree.ensure(coderoot_parts)
                    made_source_node = True
                ev += 1
                parent = (stack[-1] if stack
                          else tree.ensure(coderoot_parts + file_parts))
                content = doc_text(a["body"])
                info = a.get("callable") or {}
                title = info.get("name") or first_line(content) or "(untitled)"
                node = {"id": tree._node_id(rel + "#n" + str(ev)),
                        "title": title,
                        "content": content,
                        "children": [],
                        "expanded": False}
                parent["children"].append(node)
                last = node
                stack.append(node)
                continue
            if a["kind"] not in ("doc", "docseq", "docclose", "sub"):
                continue
            ev += 1
            if a["kind"] == "docclose":
                if stack:
                    stack.pop()
                continue
            if not made_source_node:
                tree.ensure(coderoot_parts)
                made_source_node = True
            if stack:
                parent = stack[-1]
            else:
                parent = tree.ensure(coderoot_parts + file_parts)
            content = doc_text(a["body"])
            node = {"id": tree._node_id(rel + "#n" + str(ev)),
                    "title": first_line(content) or "(untitled)",
                    "content": content,
                    "children": [],
                    "expanded": False}
            if a["kind"] == "docseq":
                node["pinned"] = True
            parent["children"].append(node)
            last = node
            if a["kind"] in ("doc", "docseq"):
                stack.append(node)

    # Phase 3: custom nodes defined after the anchor trail the anchor file.
    if anchor_rel is not None and anchor_line is not None:
        for rel, actions in file_actions:
            if rel != anchor_rel:
                continue
            for a in actions:
                if a["kind"] not in CUSTOM_KINDS:
                    continue
                if a.get("line", 1) < anchor_line:
                    continue
                apply_custom(a, tuple(rel.split("/")))

    # Phase 4: remaining custom nodes (from non-anchor files) in the order
    # they were encountered in the source.
    for rel, actions in file_actions:
        file_parts = tuple(rel.split("/"))
        led_anchor = rel == anchor_rel and anchor_line is not None
        led_coderoot = (rel == coderoot_rel and coderoot_line is not None)
        for a in actions:
            if a["kind"] not in CUSTOM_KINDS:
                continue
            if led_coderoot and a.get("line", 1) < coderoot_line:
                continue
            if led_anchor:
                continue
            apply_custom(a, file_parts)

    if ALPHABETICAL:
        source_root = tree.by_path.get(coderoot_parts)
        if source_root is not None:
            sort_source_tree(source_root)

    # A node's display name is its first content line (mirroring the app's
    # title sync).  When a node's saved title differs from that line - e.g.
    # a custom node whose body doesn't restate its path name - prepend the
    # name so the document reads correctly.
    def _sync_title(ns):
        for n in ns:
            content = n.get("content", "")
            if content and first_line(content) != n["title"]:
                n["content"] = n["title"] + "\n\n" + content
            _sync_title(n.get("children", []))
    _sync_title(tree.children)

    return tree.children


# ----------------------------------------------------------------------
# Preserving user state across rebuilds
# ----------------------------------------------------------------------

THEME_STYLE_RE = re.compile(
    r'(<style id="theme_styles">)([\s\S]*?)(</style>)')
PRESERVED_VARS = ("bookmarks", "currentTheme", "themes")


def find_js_declaration(text, name):
    """Return (start, end) spanning `let <name> = <value>;` or None.

    The value is scanned with bracket depth and string literals respected, so
    multi-line objects/arrays (including nested braces) are handled.
    """
    m = re.search(r"^[ \t]*let\s+" + re.escape(name) + r"\s*=", text, re.M)
    if not m:
        return None
    i, n = m.end(), len(text)
    depth = 0
    while i < n:
        c = text[i]
        if c in "\"'`":
            quote = c
            i += 1
            while i < n:
                if text[i] == "\\":
                    i += 2
                    continue
                if text[i] == quote:
                    i += 1
                    break
                i += 1
            continue
        if c in "[{(":
            depth += 1
        elif c in "]})":
            depth = max(0, depth - 1)
        elif c == ";" and depth == 0:
            return m.start(), i + 1
        i += 1
    return None


def preserve_user_state(html, previous):
    """Copy bookmarks and theme state from the previous output into `html`.

    The app stores these directly in the saved document, so a full rebuild
    from the template would otherwise reset them.
    """
    if not previous:
        return html
    for name in PRESERVED_VARS:
        old = find_js_declaration(previous, name)
        new = find_js_declaration(html, name)
        if old is None or new is None:
            continue
        html = html[:new[0]] + previous[old[0]:old[1]] + html[new[1]:]
    old_style = THEME_STYLE_RE.search(previous)
    new_style = THEME_STYLE_RE.search(html)
    if old_style and new_style:
        html = (html[:new_style.start(2)] + old_style.group(2)
                + html[new_style.end(2):])
    return html


# ----------------------------------------------------------------------
# Caller links
# ----------------------------------------------------------------------

def _mask_code(src, lang):
    """Return `src` with comments and string literals blanked out, keeping
    line breaks and character positions intact, so call sites can be found
    with plain regular expressions."""
    out = list(src)
    n = len(src)
    i = 0

    def blank(a, b):
        for k in range(a, min(b, n)):
            if out[k] != "\n":
                out[k] = " "

    while i < n:
        c = src[i]
        if c in lang.string_delimiters:
            quote = c
            start = i
            i += 1
            while i < n:
                if src[i] == "\\":
                    i += 2
                    continue
                if src[i] == quote:
                    i += 1
                    break
                i += 1
            blank(start, i)
            continue
        if lang.line_comment and src.startswith(lang.line_comment, i):
            j = src.find("\n", i)
            j = n if j == -1 else j
            blank(i, j)
            i = j
            continue
        if lang.block_open and src.startswith(lang.block_open, i):
            j = src.find(lang.block_close, i + len(lang.block_open))
            j = n if j == -1 else j + len(lang.block_close)
            blank(i, j)
            i = j
            continue
        i += 1
    return "".join(out)


def _caller_link(title, method):
    """Render one caller as a help-system note link when possible.

    The help system resolves `_Title_` links by node title, so the link
    target is the caller node's title; the method name is used as the
    visible label.  Titles containing underscores cannot be expressed as a
    note link, so those fall back to plain text."""
    title = title or ""
    method = method or title
    if title and "_" not in title and "\n" not in title:
        label = method.replace("[", "(").replace("]", ")")
        return "[%s]_%s_" % (label, title)
    if title and method and method != title:
        return "%s (%s)" % (title, method)
    return title or method or "(untitled)"


def _node_link(title):
    """Render a node title as a help-system note link when possible."""
    title = title or ""
    if title and "_" not in title and "\n" not in title:
        return "_%s_" % title
    return title or "(untitled)"


def _call_link(title, method):
    """Render a call as [method]_Title_ when the title can be linked."""
    link = _node_link(title)
    label = (method or "").replace("[", "(").replace("]", ")")
    if label and link.startswith("_") and link.endswith("_"):
        return "[%s]%s" % (label, link)
    return link


def _insert_link_block(body, placeholder, heading, entries):
    """Replace placeholder with a heading and one indented entry per line."""
    lines = [heading]
    if entries:
        lines.extend("    " + entry for entry in entries)
    else:
        lines[0] = heading + " (none found)"
    base = _content_base(body)
    ind = " " * base
    block = "\n".join(ind + ln for ln in lines)
    found = False
    out = []
    for ln in body.split("\n"):
        if placeholder in ln:
            found = True
            out.append(block)
        else:
            out.append(ln)
    if not found:
        out.extend(["", block])
    return "\n".join(out)


def _insert_callers(body, callers):
    """Replace CALLER_PLACEHOLDER with the 'Called By' block (or append one
    when the placeholder is missing)."""
    entries = [_caller_link(title, method) for title, method in callers]
    return _insert_link_block(body, CALLER_PLACEHOLDER, "Called By:", entries)


def _insert_calls(body, calls):
    """Replace CALLS_PLACEHOLDER with the 'Calls' block (or append one when
    the placeholder is missing)."""
    entries = [_call_link(title, method) for title, method in calls]
    return _insert_link_block(body, CALLS_PLACEHOLDER, "Calls:", entries)


def _file_regions(actions):
    """Return (start_line, end_line, action) for every doc region in a file.

    A doc/docseq action opens a region that stays open until its closing
    docclose, so calls anywhere between those lines belong to that node."""
    stack = []
    regions = []
    for action in actions:
        kind = action["kind"]
        if kind in ("doc", "docseq"):
            stack.append(action)
        elif kind == "docclose" and stack:
            opened = stack.pop()
            regions.append((opened.get("line", 1),
                            action.get("line", opened.get("line", 1)),
                            opened))
    for opened in stack:
        regions.append((opened.get("line", 1), float("inf"), opened))
    return regions


def _namespace_qualifiers(code):
    """Namespace names declared in a source file (aliases excluded)."""
    quals = set()
    pattern = re.compile(r"(?m)^[ \t]*namespace\s+([A-Za-z_][A-Za-z0-9_:]*)\s*(.*)$")
    for match in pattern.finditer(code):
        if match.group(2).lstrip().startswith("="):
            continue
        for part in match.group(1).split("::"):
            if part:
                quals.add(part)
    return quals


def _definition_qualifiers(rel, info):
    """Names a definition can be qualified by: its class (from a
    Class::Name signature) plus its source module/file stem."""
    quals = set()
    signature = info.get("signature") or ""
    name = info.get("name") or ""
    open_ = signature.find("(")
    decl = signature[:open_] if open_ != -1 else signature
    if name:
        match = re.search(
            r"((?:[A-Za-z_][A-Za-z0-9_]*\s*::\s*)+)"
            + re.escape(name) + r"\s*$", decl)
        if match:
            for part in match.group(1).split("::"):
                part = part.strip()
                if part:
                    quals.add(part)
    parts = rel.split("/")
    if len(parts) > 1:
        quals.add(parts[0])
    quals.add(os.path.splitext(parts[-1])[0])
    return quals


def _call_qualifiers(code, pos):
    """Qualifier segments directly before a call (links::Lower -> links)."""
    prefix = code[max(0, pos - 200):pos]
    match = re.search(r"((?:[A-Za-z_][A-Za-z0-9_]*\s*::\s*)+)$", prefix)
    if not match:
        return set()
    return {part.strip() for part in match.group(1).split("::") if part.strip()}


def annotate_callers(file_actions, rel_langs):
    """Add 'Calls' and 'Called By' link lists to documented methods.

    Call sites are matched with the per-language call_regexes from
    langs/*.json and resolved to documented !_method/!_ctor definitions.
    A call inside a definition's body is listed under Calls; the same call is
    attributed to the innermost enclosing doc region for Called By.  When a
    name has several definitions, definitions in the caller's own file are
    preferred."""
    actions_by_rel = dict(file_actions)
    sources = {}
    masks = {}
    file_quals = {}
    for rel, (path, lang) in rel_langs.items():
        try:
            with open(path, "r", encoding="utf-8", errors="replace") as f:
                source = f.read()
        except OSError:
            continue
        sources[rel] = source
        masks[rel] = _mask_code(source, lang)
        file_quals[rel] = _namespace_qualifiers(masks[rel])

    targets = []
    for rel, actions in file_actions:
        for action in actions:
            info = action.get("callable")
            if not info or not info.get("is_definition"):
                continue
            title = first_line(doc_text(action["body"])) or "(untitled)"
            quals = _definition_qualifiers(rel, info)
            quals |= file_quals.get(rel, set())
            targets.append({"rel": rel, "action": action, "info": info,
                            "title": title, "qualifiers": quals})
    if not targets:
        return

    by_name = {}
    ctor_names = set()
    for target in targets:
        name = target["info"].get("name") or ""
        if not re.match(r"^[A-Za-z_][A-Za-z0-9_]*$", name):
            continue
        by_name.setdefault(name, []).append(target)
        if target["info"].get("kind") == "ctor":
            ctor_names.add(name)

    pattern_cache = {}

    def patterns_for(name, lang):
        key = (name, id(lang))
        if key not in pattern_cache:
            templates = list(lang.call_regexes.get("any", []))
            if name in ctor_names:
                templates.extend(lang.call_regexes.get("ctor", []))
            escaped = re.escape(name)
            pattern_cache[key] = [re.compile(t.replace("{name}", escaped))
                                  for t in templates]
        return pattern_cache[key]

    titles = {}

    def title_of(action):
        key = id(action)
        if key not in titles:
            titles[key] = first_line(doc_text(action["body"])) or "(untitled)"
        return titles[key]

    rel_defs = {}
    for target in targets:
        info = target["info"]
        if info.get("body_open") is not None and info.get("body_end") is not None:
            rel_defs.setdefault(target["rel"], []).append(target)

    callers = {}
    calls = {}
    for rel, (path, lang) in rel_langs.items():
        actions = actions_by_rel.get(rel, [])
        regions = _file_regions(actions)
        if not regions:
            continue
        is_header = os.path.splitext(path)[1].lower() in HEADER_EXTS
        src = sources.get(rel)
        code = masks.get(rel)
        if src is None or code is None:
            continue
        line_starts = [0]
        line_starts.extend(i + 1 for i, c in enumerate(src) if c == "\n")
        line = 0
        for name, definitions in by_name.items():
            local_defs = [d for d in definitions if d["rel"] == rel]
            for pattern in patterns_for(name, lang):
                for match in pattern.finditer(code):
                    pos = match.start()
                    if any(d["info"].get("start") is not None
                           and d["info"].get("body_open") is not None
                           and d["info"]["start"] <= pos <= d["info"]["body_open"]
                           for d in local_defs):
                        continue
                    qualifiers = set()
                    if match.group(0).startswith(name):
                        qualifiers = _call_qualifiers(code, pos)
                    if qualifiers:
                        matching = []
                        best = 0
                        for d in definitions:
                            score = len(qualifiers & d["qualifiers"])
                            if score > best:
                                best = score
                                matching = [d]
                            elif score == best and score > 0:
                                matching.append(d)
                        if not matching:
                            continue
                        local_matching = [d for d in matching
                                          if d["rel"] == rel]
                        candidates = local_matching if local_matching else matching
                    else:
                        candidates = local_defs if local_defs else definitions

                    line = bisect.bisect_right(line_starts, pos)
                    caller_action = None
                    best_start = -1
                    for start, end, action in regions:
                        if start <= line <= end and start > best_start:
                            best_start = start
                            caller_action = action
                    if not is_header and caller_action is not None:
                        caller_method = ((caller_action.get("callable") or {})
                                         .get("name", ""))
                        caller_title = title_of(caller_action)
                        caller_key = (caller_title, caller_method)
                    elif not is_header:
                        # The call sits outside every documented region (e.g.
                        # an undocumented helper); link to the file node so
                        # the method still shows up as used.
                        base = os.path.basename(rel)
                        caller_key = ("file", rel, line)
                        caller_title = base
                        caller_method = "%s:%d" % (base, line)
                    else:
                        caller_key = None

                    enclosing = None
                    best_open = -1
                    for defined in rel_defs.get(rel, []):
                        body_open = defined["info"].get("body_open")
                        body_end = defined["info"].get("body_end")
                        if (body_open is not None and body_end is not None
                                and body_open < pos < body_end
                                and body_open > best_open):
                            enclosing = defined
                            best_open = body_open

                    for target in candidates:
                        if caller_key is not None:
                            bucket = callers.setdefault(id(target["action"]), {})
                            bucket[caller_key] = (caller_title, caller_method)
                        if enclosing is not None and target["action"] is not enclosing["action"]:
                            bucket = calls.setdefault(
                                id(enclosing["action"]), {})
                            bucket[id(target["action"])] = target

    for target in targets:
        bucket = callers.get(id(target["action"]), {})
        entries = sorted(bucket.values(),
                         key=lambda e: ((e[0] or "").lower(),
                                        (e[1] or "").lower()))
        target["action"]["body"] = _insert_callers(target["action"]["body"],
                                                   entries)
        bucket = calls.get(id(target["action"]), {})
        called = sorted(bucket.values(),
                        key=lambda t: ((t["title"] or "").lower(),
                                       (t["info"].get("name") or "").lower()))
        entries = [(t["title"], t["info"].get("name") or "") for t in called]
        target["action"]["body"] = _insert_calls(target["action"]["body"],
                                                 entries)
        target["action"].pop("callable", None)


# ----------------------------------------------------------------------
# Per-language help documents
# ----------------------------------------------------------------------

def _help_slug(lang):
    """File stem of a language config, e.g. langs/cpp.json -> 'cpp'."""
    return os.path.splitext(os.path.basename(lang.source))[0]


def build_help_files(languages, template_html, out_dir):
    """Write one help_<lang>.html per language config.

    Each file is a full copy of `template_html` with its <title>, `fileName`
    and `let treeData` replaced by a cheatsheet generated from that language's
    delimiters and markers.  Returns [(path, lang_name, node_count), ...].
    """
    if HERE not in sys.path:
        sys.path.insert(0, HERE)
    import helpgen

    os.makedirs(out_dir, exist_ok=True)
    written = []
    for lang in languages:
        nodes = helpgen.build_help_tree(lang)
        slug = _help_slug(lang)
        out_path = os.path.join(out_dir, "help_%s.html" % slug)
        payload = json.dumps(nodes, indent=2)
        title = "%s - %s" % (HELP_TITLE, lang.name)
        html = re.sub(r"<title>.*?</title>",
                      lambda m: "<title>%s</title>" % title,
                      template_html, count=1)
        html = re.sub(r"let\s+treeData\s*=\s*\[[\s\S]*?\];",
                      lambda m: "let treeData = " + payload + ";",
                      html, count=1)
        html = re.sub(r'let\s+fileName\s*=\s*"[^"]*";',
                      'let fileName = "help_%s";' % slug, html, count=1)
        previous = None
        if os.path.isfile(out_path):
            with open(out_path, "r", encoding="utf-8",
                      errors="replace") as f:
                previous = f.read()
        html = preserve_user_state(html, previous)
        with open(out_path, "w", encoding="utf-8") as f:
            f.write(html)
        written.append((out_path, lang.name, count_nodes(nodes)))
    return written


# ----------------------------------------------------------------------
# Main
# ----------------------------------------------------------------------

def count_nodes(nodes):
    total = 0
    for n in nodes:
        total += 1 + count_nodes(n.get("children", []))
    return total


def _sort_levels(children):
    """Sort one sibling list: source nodes alphabetically (by title,
    case-insensitive) while pinned nodes (custom nodes and /*> doc blocks)
    stay at their encountered slots, then recurse into each child."""
    slots = [i for i, n in enumerate(children) if n.get("pinned")]
    sources = [n for n in children if not n.get("pinned")]
    sources.sort(key=lambda n: n["title"].lower())
    it = iter(sources)
    out = []
    for i in range(len(children)):
        out.append(children[i] if i in slots else next(it))
    children[:] = out
    for n in children:
        _sort_levels(n.get("children", []))


def sort_source_tree(node):
    """Alphabetically sort the descendants of the source-code root node
    only; pinned nodes everywhere keep their encountered order."""
    _sort_levels(node.get("children", []))


def main():
    global ALPHABETICAL, TEMPLATE, OUTPUT, SRC_ROOT

    parser = argparse.ArgumentParser(
        description="Harvest doc comments from src/ into devnotes.html")
    parser.add_argument("--sort", dest="alphabetical", action="store_true",
                        default=None, help="order nodes alphabetically (default)")
    parser.add_argument("--no-sort", dest="alphabetical", action="store_false",
                        help="keep nodes in source order")
    parser.add_argument("--no-help", action="store_true",
                        help="skip generating the per-language help_<lang>.html files")
    args = parser.parse_args()
    if args.alphabetical is not None:
        ALPHABETICAL = args.alphabetical

    settings = load_settings(MAIN_CONFIG)
    SRC_ROOT = resolve_path(HERE, settings.get("source", DEFAULT_SOURCE))
    OUTPUT = os.path.join(
        resolve_path(HERE, settings.get("output", DEFAULT_OUTPUT)),
        settings.get("output_file", OUTPUT_FILENAME))
    TEMPLATE = resolve_path(HERE, settings.get("template", DEFAULT_TEMPLATE))
    HELP_OUTPUT = resolve_path(
        HERE, settings.get("help_output", DEFAULT_HELP_OUTPUT))

    if not os.path.isfile(TEMPLATE):
        print("! Error: template not found: %s" % TEMPLATE, file=sys.stderr)
        return 1

    languages = load_languages(LANG_DIR)
    if not languages:
        print("! Error: no language configs found in %s" % LANG_DIR,
              file=sys.stderr)
        return 1
    ext_map = extension_map(languages)

    file_actions = []
    rel_langs = {}
    coderoot = None
    coderoot_rel = None
    coderoot_line = None
    structure = None
    structure_rel = None
    structure_line = None

    # walk src/ recursively, keeping the files a language config claims
    src_files = []
    for dirpath, dirnames, filenames in os.walk(SRC_ROOT):
        dirnames[:] = sorted(d for d in dirnames if not d.startswith("."))
        for fn in sorted(filenames):
            lang = ext_map.get(os.path.splitext(fn)[1].lower())
            if lang is not None:
                src_files.append((os.path.join(dirpath, fn), lang))
    src_files.sort(key=lambda p: p[0])

    for path, lang in src_files:
        rel = os.path.relpath(path, SRC_ROOT).replace(os.sep, "/")
        rel_langs[rel] = (path, lang)
        actions = classify(scan_file(path, lang), lang)
        file_actions.append((rel, actions))
        for a in actions:
            if a["kind"] != "config":
                continue
            if a["key"] == "coderoot":
                coderoot = a["value"]
                coderoot_rel = rel
                coderoot_line = a.get("line")
            elif a["key"] == "structure":
                structure = a["value"]
                structure_rel = rel
                structure_line = a.get("line", 1)

    annotate_callers(file_actions, rel_langs)

    if coderoot is None:
        coderoot = "/src"

    structure_note = None
    structure_walk = None
    if structure is not None:
        note_path, override = parse_structure_value(structure)
        if not note_path:
            note_path = "/Project Structure"
        parts = split_path(note_path)
        if parts:
            structure_note = note_path
            structure_walk = resolve_path(HERE, override) if override else SRC_ROOT
            content = parts[-1] + "\n\n" + directory_tree(structure_walk)
            action = {"kind": "structure", "path": note_path,
                      "body": content, "line": structure_line}
            for rel, actions in file_actions:
                if rel != structure_rel:
                    continue
                position = len(actions)
                for i, existing in enumerate(actions):
                    if existing.get("line", 1) > structure_line:
                        position = i
                        break
                actions.insert(position, action)
                break
        else:
            print("! Warning: empty structure note path; ignoring", file=sys.stderr)

    anchor_rel, anchor_line = find_anchor(src_files)
    nodes = build_tree(file_actions, coderoot, anchor_rel, anchor_line,
                       coderoot_rel, coderoot_line)
    # drop the internal pin marker used only by the source sort
    def _strip(ns):
        for n in ns:
            n.pop("pinned", None)
            _strip(n.get("children", []))
    _strip(nodes)
    payload = json.dumps(nodes, indent=2)

    previous = None
    if os.path.isfile(OUTPUT):
        with open(OUTPUT, "r", encoding="utf-8", errors="replace") as f:
            previous = f.read()

    with open(TEMPLATE, "r", encoding="utf-8") as f:
        template_html = f.read()

    html = template_html
    html = re.sub(r"<title>.*?</title>", lambda m: "<title>%s</title>" % TITLE,
                  html, count=1)
    html = re.sub(r"let\s+treeData\s*=\s*\[[\s\S]*?\];",
                  lambda m: "let treeData = " + payload + ";",
                  html, count=1)
    html = preserve_user_state(html, previous)

    os.makedirs(os.path.dirname(OUTPUT), exist_ok=True)
    with open(OUTPUT, "w", encoding="utf-8") as f:
        f.write(html)

    print("Generated: %s" % OUTPUT)
    print("  title:      %s" % TITLE)
    print("  source:     %s" % SRC_ROOT)
    print("  coderoot:   %s" % coderoot)
    if structure_note is not None:
        print("  structure:  %s <- %s" % (structure_note, structure_walk))
    print("  files:      %d" % len(src_files))
    print("  doc nodes:  %d" % count_nodes(nodes))

    if not args.no_help:
        for path, name, total in build_help_files(
                languages, template_html, HELP_OUTPUT):
            print("Generated: %s" % path)
            print("  language:   %s" % name)
            print("  doc nodes:  %d" % total)
    return 0


if __name__ == "__main__":
    sys.exit(main())
