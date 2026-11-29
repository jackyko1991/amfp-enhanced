"""Tests for the side-by-side installer (tools/install_2026.py), on a fake game folder."""
import hashlib
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import install_2026 as inst  # noqa: E402

MAIN_INIT = '''<ConfigFiles
\tResources = "resources.cfg"
\tMaterials = "materials.cfg"
\tGame = "config/game.cfg"
\tMenu = "config/menu.cfg"
\tDefaultMainSettings = "config/default_main_settings.cfg"
\tDefaultMainSettingsSDL2 = "config/default_main_settings_sdl2.cfg"
\tDefaultUserKeysSDL2\t= "config/default_user_keys_sdl2.cfg"
/>
<Directories
\tMainSaveFolder = "Pig"
\tBaseLanguageFolder = "config/"
\tGameLanguageFolder = "config/lang_main/"
/>
'''
KEYS = '''<Inventory Primary="Keyboard.Tab" Secondary="GamepadButton.Button B" />
<Crouch Primary="Keyboard.LeftControl" Secondary="GamepadButton.Button B" />
<QuestLog Primary="Keyboard.M" Secondary="GamepadButton.Button LeftStick" />
<RecentText Primary="Keyboard.N" Secondary="" />
'''
SETTINGS = ('<Graphics TextureQuality="0" TextureFilter="1" TextureAnisotropy="0.000000" Shadows="1" '
            'SSAOActive="true" SSAOSamples="8" ShadowQuality="1" ParallaxQuality="0" />\n'
            '<Screen Width="0" Height="0" Display="0" FullScreen="true" />\n')
RESOURCES = '<Resources>\n  <Directory Path="/fonts" AddSubDirs="false" />\n</Resources>'


@pytest.fixture
def game(tmp_path):
    g = tmp_path / "Machine for Pigs"
    (g / "config" / "lang_main").mkdir(parents=True)
    (g / "config" / "main_init.cfg").write_text(MAIN_INIT, encoding="utf-8")
    (g / "config" / "default_user_keys_sdl2.cfg").write_text(KEYS, encoding="utf-8")
    (g / "config" / "default_main_settings_sdl2.cfg").write_text(SETTINGS, encoding="utf-8")
    (g / "config" / "game.cfg").write_text("<Game />", encoding="utf-8")
    (g / "config" / "base_english.lang").write_text("<LANGUAGE />", encoding="utf-8")
    (g / "config" / "lang_main" / "english.lang").write_text("<LANGUAGE />", encoding="utf-8")
    (g / "resources.cfg").write_text(RESOURCES, encoding="utf-8")
    (g / "aamfp.exe").write_bytes(b"stock exe")
    return g


@pytest.fixture
def payload(tmp_path):
    p = tmp_path / "payload"
    (p / "lang").mkdir(parents=True)
    (p / "aamfp.exe").write_bytes(b"2026 exe")
    (p / "lang" / "amfp2026_english.lang").write_text("<LANGUAGE />", encoding="utf-8")
    return p


def tree_hashes(root: Path) -> dict:
    return {str(f.relative_to(root)): hashlib.sha256(f.read_bytes()).hexdigest()
            for f in root.rglob("*") if f.is_file()}


def test_main_init_points_everything_at_amfp2026():
    out = inst.make_main_init(MAIN_INIT)
    assert 'Resources = "amfp2026/resources.cfg"' in out
    assert 'Game = "amfp2026/game.cfg"' in out
    assert 'DefaultMainSettingsSDL2 = "amfp2026/default_main_settings_sdl2.cfg"' in out
    assert 'DefaultUserKeysSDL2\t= "amfp2026/default_user_keys_sdl2.cfg"' in out
    assert 'BaseLanguageFolder = "amfp2026/lang/"' in out
    assert 'GameLanguageFolder = "amfp2026/lang_main/"' in out
    assert 'MainSaveFolder = "Pig2026"' in out      # never shares saves with the stock game
    assert 'Menu = "config/menu.cfg"' in out         # untouched entries stay stock


def test_user_keys_xbox360_layout():
    out = inst.patch_user_keys(KEYS)
    assert '<QuestLog Primary="Keyboard.M" Secondary="GamepadButton.Button DpadRight" />' in out
    assert '<RecentText Primary="Keyboard.N" Secondary="GamepadButton.Button DpadLeft" />' in out
    assert '<Inventory Primary="Keyboard.Tab" Secondary="GamepadButton.Button Back" />' in out
    assert '<Crouch Primary="Keyboard.LeftControl" Secondary="GamepadButton.Button B" />' in out


def test_default_settings_get_the_graphics_batch():
    out = inst.patch_default_main_settings(SETTINGS)
    for attr in ['TextureFilter="2"', 'TextureAnisotropy="16.000000"', 'ShadowQuality="2"',
                 'ParallaxQuality="1"', 'SSAOSamples="16"', 'SmoothShadows="true"', 'HDShadows="true"']:
        assert attr in out
    assert 'FullScreen="true"' in out


def test_resources_list_override_first():
    out = inst.make_resources(RESOURCES)
    assert out.index("/amfp2026/override") < out.index("/fonts")


def test_install_writes_only_new_files_and_uninstall_restores(game, payload):
    before = tree_hashes(game)
    inst.install(game, payload)
    after = tree_hashes(game)
    # every stock file is byte-identical
    assert all(after[k] == v for k, v in before.items())
    for rel in ["aamfp_2026.exe", "amfp2026/main_init.cfg", "amfp2026/game.cfg", "amfp2026/resources.cfg",
                "amfp2026/default_user_keys_sdl2.cfg", "amfp2026/default_main_settings_sdl2.cfg",
                "amfp2026/lang/base_english.lang", "amfp2026/lang/amfp2026_english.lang",
                "amfp2026/lang_main/english.lang", "amfp2026/install_manifest.json"]:
        assert (game / rel).is_file(), rel
    assert (game / "aamfp_2026.exe").read_bytes() == b"2026 exe"
    inst.install(game, payload)  # idempotent
    inst.uninstall(game)
    assert tree_hashes(game) == before
    assert not (game / "amfp2026").exists()


def test_uninstall_keeps_files_the_player_changed(game, payload):
    inst.install(game, payload)
    (game / "amfp2026" / "game.cfg").write_text("<Game edited='yes' />", encoding="utf-8")
    inst.uninstall(game)
    assert (game / "amfp2026" / "game.cfg").read_text(encoding="utf-8") == "<Game edited='yes' />"
    assert not (game / "aamfp_2026.exe").exists()


def test_refuses_a_folder_that_is_not_the_game(tmp_path, payload):
    with pytest.raises(SystemExit):
        inst.install(tmp_path, payload)


def test_skips_files_the_stock_tc_mod_installed(game, payload):
    # The TC mod's stock build lives in config/; its 2026 build installs its own copies.
    (game / "config" / "base_tchinese.lang").write_text("<LANGUAGE stock-tc />", encoding="utf-8")
    (game / "config" / "lang_main" / "tchinese.lang").write_text("<LANGUAGE stock-tc />", encoding="utf-8")
    (game / "amfp_tc_install.json").write_text(
        '{"mod": "amfp_tc", "files": [{"path": "config/base_tchinese.lang", "sha256": "x"},'
        ' {"path": "config/lang_main/tchinese.lang", "sha256": "y"}]}', encoding="utf-8")
    inst.install(game, payload)
    assert not (game / "amfp2026" / "lang" / "base_tchinese.lang").exists()
    assert not (game / "amfp2026" / "lang_main" / "tchinese.lang").exists()
    assert (game / "amfp2026" / "lang" / "base_english.lang").exists()


def test_new_profiles_start_on_the_modern_preset(game, payload):
    (game / "config" / "default_user_settings.cfg").write_text(
        '<Input InvertMouse="false" SmoothMouse="true" MouseSensitivity="1.0" />\n<Game ShowCrossHair="true" />\n',
        encoding="utf-8")
    text = (game / "config" / "main_init.cfg").read_text(encoding="utf-8").replace(
        "\tDefaultUserKeysSDL2", '\tDefaultUserSettings = "config/default_user_settings.cfg"\n\tDefaultUserKeysSDL2')
    (game / "config" / "main_init.cfg").write_text(text, encoding="utf-8")
    inst.install(game, payload)
    init = (game / "amfp2026" / "main_init.cfg").read_text(encoding="utf-8")
    assert 'DefaultUserSettings = "amfp2026/default_user_settings.cfg"' in init
    user = (game / "amfp2026" / "default_user_settings.cfg").read_text(encoding="utf-8")
    assert 'SmoothMouse="false"' in user
    for attr in ['ScriptedMotion="Reduced"', 'ShowControlsHud="true"', 'ReduceHeadBob="true"']:
        assert attr in user
