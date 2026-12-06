# SPDX-License-Identifier: MIT
"""These tests drive the size gate with synthetic objdump output (CR-9).

The fake listing is chosen by each test, so no cross toolchain is needed.
"""

import os
import subprocess
from pathlib import Path

import pytest
from house.api import Repo

from repo_tools import gate_footprint
from repo_tools.gate_footprint import GATE, sections

KIB = 1024
ELF = "build-x/probe.elf"
TABLE = (
    '[[footprint]]\nname = "probe"\nelf = "build-x/probe.elf"\n'
    "ram_kib = 8\nflash_kib = 32\n"
)


def listing(*rows):
    """Return objdump -h text for (name, size, vma, lma, flags) rows."""
    lines = ["Sections:", "Idx Name Size VMA LMA File off Algn"]
    for index, (name, size, vma, lma, flags) in enumerate(rows):
        lines.append(
            f"  {index} {name} {size:08x} {vma:08x} {lma:08x} 00001000 2**2",
        )
        lines.append("                  " + ", ".join(flags))
    return "\n".join(lines)


def image(*, ram, flash):
    return listing(
        (".text", flash, 0x8000, 0x8000, ("ALLOC", "LOAD", "READONLY", "CODE")),
        (".bss", ram, 0x20000000, 0x20000000, ("ALLOC",)),
    )


@pytest.fixture
def repo(tmp_path, monkeypatch):
    root = tmp_path / "repo"
    (root / "build-x").mkdir(parents=True)
    (root / "main.cpp").write_text("int main() {}\n", encoding="utf-8")
    subprocess.run(["git", "-C", str(root), "init", "--quiet"], check=True)
    subprocess.run(["git", "-C", str(root), "add", "main.cpp"], check=True)
    budget = tmp_path / "footprint.toml"
    budget.write_text(TABLE, encoding="utf-8")
    monkeypatch.setattr(gate_footprint, "BUDGET", budget)
    return Repo(root, {"house": {"platform": "infra"}})


def build(repo, monkeypatch, text):
    """Create a fresh image whose measured sections are `text`."""
    elf = repo.root / ELF
    elf.write_bytes(b"")
    later = (repo.root / "main.cpp").stat().st_mtime + 100
    os.utime(elf, (later, later))
    monkeypatch.setattr(gate_footprint, "objdump", lambda _: text)


def test_sections_count_ram_and_flash_by_placement():
    ram, flash = sections(image(ram=300, flash=1000))
    assert (ram, flash) == (300, 1000)


def test_sections_leave_heap_and_stack_out_of_ram():
    text = listing(
        (".text", 64, 0x8000, 0x8000, ("ALLOC", "LOAD", "READONLY", "CODE")),
        (".heap", 4096, 0x20000000, 0x20000000, ("ALLOC",)),
        (".stack_dummy", 2048, 0x20001000, 0x20001000, ("ALLOC",)),
        (".data", 16, 0x20002000, 0x8040, ("ALLOC", "LOAD", "DATA")),
    )
    assert sections(text) == (16, 80)


def test_an_image_within_both_budgets_passes(repo, monkeypatch):
    build(repo, monkeypatch, image(ram=8 * KIB, flash=32 * KIB))
    result = GATE.run(repo, ())
    assert result.status == 0
    assert "static RAM 8.0 KiB of 8 KiB" in result.message


def test_ram_over_budget_fails_with_a_finding(repo, monkeypatch):
    build(repo, monkeypatch, image(ram=8 * KIB + 1, flash=100))
    result = GATE.run(repo, ())
    assert result.status == 1
    assert [finding.message for finding in result.findings] == [
        "probe: static RAM 8.0 KiB exceeds its 8 KiB budget",
    ]


def test_flash_over_budget_fails_with_a_finding(repo, monkeypatch):
    build(repo, monkeypatch, image(ram=100, flash=32 * KIB + 1))
    result = GATE.run(repo, ())
    assert result.status == 1
    assert "flash" in result.findings[0].message


def test_a_missing_image_cannot_run(repo):
    result = GATE.run(repo, ())
    assert result.status == 2
    assert "no image at build-x/probe.elf" in result.message


def test_an_image_older_than_a_source_cannot_run(repo, monkeypatch):
    build(repo, monkeypatch, image(ram=1, flash=1))
    earlier = (repo.root / "main.cpp").stat().st_mtime - 100
    os.utime(repo.root / ELF, (earlier, earlier))
    result = GATE.run(repo, ())
    assert result.status == 2
    assert "older than a tracked source" in result.message


def test_an_image_without_loaded_sections_cannot_run(repo, monkeypatch):
    build(repo, monkeypatch, listing((".bss", 4, 0x20000000, 0x20000000, ("ALLOC",))))
    assert GATE.run(repo, ()).status == 2


def test_an_unreadable_budget_cannot_run(repo):
    gate_footprint.BUDGET.write_text("[[footprint]]\nname = 1\n", encoding="utf-8")
    result = GATE.run(repo, ())
    assert result.status == 2
    assert "each table needs" in result.message


def test_an_argument_is_refused(repo):
    assert GATE.run(repo, ("--all",)).status == 2


def test_the_gate_applies_only_with_a_budget_file(repo, monkeypatch):
    assert GATE.applies(repo) is True
    monkeypatch.setattr(gate_footprint, "BUDGET", Path("absent.toml"))
    assert GATE.applies(repo) == "no absent.toml"
