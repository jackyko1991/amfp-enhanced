"""Tests for the side-by-side installer (tools/install_2026.py), on a fake game folder."""
import hashlib
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import install_enhanced as inst  # noqa: E402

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
    (g / "SDL2.dll").write_bytes(b"stock 32-bit SDL2")  # the 64-bit game's DLL has the same name
    return g


@pytest.fixture
def payload(tmp_path):
    p = tmp_path / "payload"
    (p / "lang").mkdir(parents=True)
    (p / "bin").mkdir()
    (p / "aamfp_enhanced.exe").write_bytes(b"launcher")
    (p / "bin" / "AmnesiaAMFP.exe").write_bytes(b"64-bit game")
    (p / "bin" / "SDL2.dll").write_bytes(b"64-bit SDL2")
    (p / "lang" / "enhanced_english.lang").write_text("<LANGUAGE />", encoding="utf-8")
    return p


def tree_hashes(root: Path) -> dict:
    return {str(f.relative_to(root)): hashlib.sha256(f.read_bytes()).hexdigest()
            for f in root.rglob("*") if f.is_file()}


def test_main_init_points_everything_at_amfp2026():
    out = inst.make_main_init(MAIN_INIT)
    assert 'Resources = "amfp_enhanced/resources.cfg"' in out
    assert 'Game = "amfp_enhanced/game.cfg"' in out
    assert 'DefaultMainSettingsSDL2 = "amfp_enhanced/default_main_settings_sdl2.cfg"' in out
    assert 'DefaultUserKeysSDL2\t= "amfp_enhanced/default_user_keys_sdl2.cfg"' in out
    assert 'BaseLanguageFolder = "amfp_enhanced/lang/"' in out
    assert 'GameLanguageFolder = "amfp_enhanced/lang_main/"' in out
    assert 'MainSaveFolder = "Pig"' in out          # shares saves and settings with the stock game (user decision)
    assert 'Menu = "config/menu.cfg"' in out         # untouched entries stay stock


def test_user_keys_xbox360_layout():
    out = inst.patch_user_keys(KEYS)
    assert '<QuestLog Primary="Keyboard.M" Secondary="GamepadHat.Hat 0.Right" />' in out
    assert '<RecentText Primary="Keyboard.N" Secondary="GamepadHat.Hat 0.Left" />' in out
    # AMFP has no inventory screen (its action is never created): leave that line stock.
    assert '<Inventory Primary="Keyboard.Tab" Secondary="GamepadButton.Button B" />' in out
    assert '<Crouch Primary="Keyboard.LeftControl" Secondary="GamepadButton.Button B" />' in out


def test_default_settings_get_the_graphics_batch():
    out = inst.patch_default_main_settings(SETTINGS)
    for attr in ['TextureFilter="2"', 'TextureAnisotropy="16.000000"', 'ShadowQuality="2"',
                 'ParallaxQuality="1"', 'SSAOSamples="16"', 'SmoothShadows="true"', 'HDShadows="true"',
                 'FogAmount="0.350000"', 'FogColor="0.000000"']:
        assert attr in out
    assert 'FullScreen="true"' in out


def test_resources_list_override_first():
    out = inst.make_resources(RESOURCES)
    assert out.index("/amfp_enhanced/override") < out.index("/fonts")


def test_install_writes_only_new_files_and_uninstall_restores(game, payload):
    before = tree_hashes(game)
    inst.install(game, payload)
    after = tree_hashes(game)
    # every stock file is byte-identical
    assert all(after[k] == v for k, v in before.items())
    for rel in ["aamfp_enhanced.exe", "amfp_enhanced/main_init.cfg", "amfp_enhanced/game.cfg", "amfp_enhanced/resources.cfg",
                "amfp_enhanced/default_user_keys_sdl2.cfg", "amfp_enhanced/default_main_settings_sdl2.cfg",
                "amfp_enhanced/lang/base_english.lang", "amfp_enhanced/lang/enhanced_english.lang",
                "amfp_enhanced/lang_main/english.lang", "amfp_enhanced/install_manifest.json",
                "amfp_enhanced/bin/AmnesiaAMFP.exe", "amfp_enhanced/bin/SDL2.dll"]:
        assert (game / rel).is_file(), rel
    # the launcher at the root; the 64-bit game and its DLLs in amfp_enhanced/bin, so the
    # original game's 32-bit DLL of the same name stays as it was
    assert (game / "aamfp_enhanced.exe").read_bytes() == b"launcher"
    assert (game / "amfp_enhanced" / "bin" / "SDL2.dll").read_bytes() == b"64-bit SDL2"
    assert (game / "SDL2.dll").read_bytes() == b"stock 32-bit SDL2"
    inst.install(game, payload)  # idempotent
    inst.uninstall(game)
    assert tree_hashes(game) == before
    assert not (game / "amfp_enhanced").exists()


def test_uninstall_keeps_files_the_player_changed(game, payload):
    inst.install(game, payload)
    (game / "amfp_enhanced" / "game.cfg").write_text("<Game edited='yes' />", encoding="utf-8")
    inst.uninstall(game)
    assert (game / "amfp_enhanced" / "game.cfg").read_text(encoding="utf-8") == "<Game edited='yes' />"
    assert not (game / "aamfp_enhanced.exe").exists()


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
    assert not (game / "amfp_enhanced" / "lang" / "base_tchinese.lang").exists()
    assert not (game / "amfp_enhanced" / "lang_main" / "tchinese.lang").exists()
    assert (game / "amfp_enhanced" / "lang" / "base_english.lang").exists()


def test_new_profiles_start_on_the_modern_preset(game, payload):
    (game / "config" / "default_user_settings.cfg").write_text(
        '<Input InvertMouse="false" SmoothMouse="true" MouseSensitivity="1.0" />\n<Game ShowCrossHair="true" />\n',
        encoding="utf-8")
    text = (game / "config" / "main_init.cfg").read_text(encoding="utf-8").replace(
        "\tDefaultUserKeysSDL2", '\tDefaultUserSettings = "config/default_user_settings.cfg"\n\tDefaultUserKeysSDL2')
    (game / "config" / "main_init.cfg").write_text(text, encoding="utf-8")
    inst.install(game, payload)
    init = (game / "amfp_enhanced" / "main_init.cfg").read_text(encoding="utf-8")
    assert 'DefaultUserSettings = "amfp_enhanced/default_user_settings.cfg"' in init
    user = (game / "amfp_enhanced" / "default_user_settings.cfg").read_text(encoding="utf-8")
    assert 'SmoothMouse="false"' in user
    for attr in ['ScriptedMotion="Reduced"', 'ShowControlsHud="true"', 'ReduceHeadBob="true"']:
        assert attr in user


def test_uninstall_also_removes_an_install_made_under_the_2026_names(game, payload, monkeypatch):
    # Simulate the earlier build: same layout under amfp2026/ and aamfp_2026.exe.
    monkeypatch.setattr(inst, "DIR", "amfp2026")
    monkeypatch.setattr(inst, "EXE", "aamfp_2026.exe")
    before = tree_hashes(game)
    inst.install(game, payload)
    monkeypatch.undo()
    inst.uninstall(game)
    assert tree_hashes(game) == before


def test_steam_launch_option_runs_enhanced_with_the_original_command(game):
    line = inst.steam_launch_option(game, platform="win32")
    assert line == f'"{game / "aamfp_enhanced.exe"}" %command%'


def test_steam_launch_option_on_macos_runs_the_app(game):
    line = inst.steam_launch_option(game, platform="darwin")
    assert line == f'"{game / "AMFP Enhanced.app" / "Contents" / "MacOS" / "AmnesiaAMFP"}" %command%'


@pytest.fixture
def mac_payload(tmp_path):
    p = tmp_path / "mac_payload"
    app = p / "AMFP Enhanced.app" / "Contents"
    (app / "MacOS").mkdir(parents=True)
    (app / "Frameworks").mkdir()
    (app / "MacOS" / "AmnesiaAMFP").write_bytes(b"arm64 game")
    (app / "Frameworks" / "libSDL2-2.0.0.dylib").write_bytes(b"arm64 SDL2")
    (app / "Info.plist").write_text("<plist/>", encoding="utf-8")
    (p / "lang").mkdir()
    (p / "lang" / "enhanced_english.lang").write_text("<LANGUAGE/>", encoding="utf-8")
    return p


def test_macos_app_installs_at_the_root_runnable_and_uninstalls(game, mac_payload):
    import os
    before = tree_hashes(game)
    inst.install(game, mac_payload)
    app = game / "AMFP Enhanced.app" / "Contents"
    assert (app / "MacOS" / "AmnesiaAMFP").read_bytes() == b"arm64 game"
    assert os.access(app / "MacOS" / "AmnesiaAMFP", os.X_OK)
    assert os.access(app / "Frameworks" / "libSDL2-2.0.0.dylib", os.X_OK)
    assert (game / "amfp_enhanced" / "main_init.cfg").is_file()
    # no Windows launcher or bin folder on macOS
    assert not (game / "aamfp_enhanced.exe").exists() and not (game / "amfp_enhanced" / "bin").exists()
    assert all(tree_hashes(game)[k] == v for k, v in before.items())
    inst.uninstall(game)
    assert tree_hashes(game) == before
    assert not (game / "AMFP Enhanced.app").exists() and not (game / "amfp_enhanced").exists()


def test_shortcuts_point_at_the_enhanced_exe(game, tmp_path):
    calls = []
    links = inst.create_shortcuts(game, [tmp_path / "Desktop", tmp_path / "Start"], run=lambda script: calls.append(script))
    assert [l.name for l in links] == ["AMFP Enhanced.lnk", "AMFP Enhanced.lnk"]
    assert len(calls) == 1
    assert str(game / "aamfp_enhanced.exe") in calls[0] and str(game) in calls[0]   # target and working dir
    assert "AMFP Enhanced.lnk" in calls[0]


def test_override_files_are_installed(game, payload):
    # our own textures (e.g. the comfort edge vignette) go to amfp_enhanced/override, found first
    (payload / "override" / "gui").mkdir(parents=True)
    (payload / "override" / "gui" / "amfp_comfort_vignette.tga").write_bytes(b"tga")
    inst.install(game, payload)
    assert (game / "amfp_enhanced" / "override" / "gui" / "amfp_comfort_vignette.tga").read_bytes() == b"tga"
    inst.uninstall(game)
    assert not (game / "amfp_enhanced" / "override" / "gui" / "amfp_comfort_vignette.tga").exists()
