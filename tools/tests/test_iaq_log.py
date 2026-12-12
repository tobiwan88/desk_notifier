from pathlib import Path

from iaq_log import LabelTail, label_for, row_from

SENSOR = {"ok": True, "temp_c": 23.5, "humidity": 50.0, "pressure_hpa": 950.0, "gas_ohm": 40000, "gas_valid": True,
          "score": 90, "level": "AIR GOOD", "age_ms": 2000, "temp_src": "sht40", "bme_temp_c": 22.5,
          "voc_index": 101, "voc_learning": False}


def test_label_applies_to_all_or_to_a_matching_board():
    assert label_for("cooking", "cat-ab12cd") == "cooking"
    assert label_for("cat: window open", "cat-ab12cd") == "window open"
    assert label_for("Cat: window open", "cat-ab12cd") == "window open"
    assert label_for("cat: window open", "bunny-ef34ab") is None
    assert label_for("moved: bedroom", "bunny-ef34ab") is None  # "moved" is read as a board name, so write "bunny: moved bedroom"
    assert label_for("window open at 14:30", "cat-ab12cd") == "window open at 14:30"  # a colon after a sentence is not a target
    assert label_for("  ", "cat") is None
    assert label_for("# a comment", "cat") is None


def test_row_uses_the_samples_own_time_and_new_fields():
    r = row_from(SENSOR, 1000.0, "cooking")
    assert r["unix_s"] == "998.0"
    assert r["voc_index"] == 101
    assert r["voc_learning"] == 0
    assert r["gas_valid"] == 1
    assert r["label"] == "cooking"
    old = {k: v for k, v in SENSOR.items() if not k.startswith("voc")}  # a board on the older firmware
    r = row_from(old, 1000.0)
    assert r["voc_index"] == "" and r["voc_learning"] == ""


def test_label_tail_reads_only_new_lines(tmp_path: Path):
    p = tmp_path / "labels.txt"
    p.write_text("before the start\n")
    t = LabelTail(p)
    assert t.pull("cat") == []
    with open(p, "a") as f:
        f.write("cooking\nbunny: spray\ncat: window open\n")
    assert t.pull("cat") == ["cooking", "window open"]
    assert t.pull("cat") == []
    with open(p, "a") as f:
        f.write("shower\n")
    assert t.pull("cat") == ["shower"]
    assert LabelTail(tmp_path / "missing.txt").pull("cat") == []
