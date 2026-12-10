#!/usr/bin/env python3
"""Wire FireSpread toggle through Options/OptionStrings/OptionsScreen/Minecraft/lang + bump AppConstants."""
import sys

def edit(path, old, new, count=1):
    src = open(path).read()
    assert old in src, f"anchor not found in {path}: {old[:60]!r}"
    src = src.replace(old, new, count)
    open(path, "w").write(src)
    print(f"  {path}: ok")

# --- Options.h ---
edit("src/client/Options.h",
     "\t\tstatic const Option AMBIENT_LIGHT;\n",
     "\t\tstatic const Option AMBIENT_LIGHT;\n\t\tstatic const Option FIRE_SPREAD;\n")
edit("src/client/Options.h",
     "    float ambientLight;\n",
     "    float ambientLight;\n    bool fireSpread;\n")
edit("src/client/Options.h",
     "\t\tif (option == &Option::DEBUG_MENU) renderDebug = !renderDebug;\n",
     "\t\tif (option == &Option::DEBUG_MENU) renderDebug = !renderDebug;\n\t\tif (option == &Option::FIRE_SPREAD) fireSpread = !fireSpread;\n")
edit("src/client/Options.h",
     "\t\tif (item == &Option::DEBUG_MENU)\n\t\t\treturn renderDebug;\n\t\treturn false;\n",
     "\t\tif (item == &Option::DEBUG_MENU)\n\t\t\treturn renderDebug;\n\t\tif (item == &Option::FIRE_SPREAD)\n\t\t\treturn fireSpread;\n\t\treturn false;\n")

# --- Options.cpp ---
edit("src/client/Options.cpp",
     '#include "../world/level/dimension/AmbientLight.h"\n',
     '#include "../world/level/dimension/AmbientLight.h"\n#include "../world/level/dimension/FireSpread.h"\n')
edit("src/client/Options.cpp",
     "\tambientLight = 0.5f;\n",
     "\tambientLight = 0.5f;\n\tfireSpread = true;\n")
edit("src/client/Options.cpp",
     '\tOptions::Option::AMBIENT_LIGHT      (25, "options.ambientLight",      true, false);\n',
     '\tOptions::Option::AMBIENT_LIGHT      (25, "options.ambientLight",      true, false),\n\tOptions::Option::FIRE_SPREAD        (26, "options.fireSpread",        false, true);\n')
edit("src/client/Options.cpp",
     '\taddOptionToSaveOutput(stringVec, OptionStrings::Game_DebugTickSpeed, debugTickSpeed);\n',
     '\taddOptionToSaveOutput(stringVec, OptionStrings::Game_DebugTickSpeed, debugTickSpeed);\n\taddOptionToSaveOutput(stringVec, OptionStrings::Game_FireSpread, fireSpread);\n')
edit("src/client/Options.cpp",
     '\t\tif (key == OptionStrings::Game_DebugMenu)\n\t\t\treadBool(value, renderDebug);\n',
     '\t\tif (key == OptionStrings::Game_DebugMenu)\n\t\t\treadBool(value, renderDebug);\n\t\tif (key == OptionStrings::Game_FireSpread)\n\t\t\treadBool(value, fireSpread);\n')
# sync the global on load
edit("src/client/Options.cpp",
     '\t\tif (key == OptionStrings::Game_FireSpread)\n\t\t\treadBool(value, fireSpread);\n',
     '\t\tif (key == OptionStrings::Game_FireSpread) {\n\t\t\treadBool(value, fireSpread);\n\t\t\tFireSpread::set(fireSpread);\n\t\t}\n')

# --- OptionStrings.h / .cpp ---
edit("src/client/OptionStrings.h",
     "\tstatic const char* Game_DebugMenu;\n",
     "\tstatic const char* Game_DebugMenu;\n\tstatic const char* Game_FireSpread;\n")
edit("src/client/OptionStrings.cpp",
     'const char* OptionStrings::Game_DebugMenu = "game_debug_menu";\n',
     'const char* OptionStrings::Game_DebugMenu = "game_debug_menu";\nconst char* OptionStrings::Game_FireSpread = "game_firespread";\n')

# --- OptionsScreen.cpp: add to Game group chain ---
edit("src/client/gui/screens/OptionsScreen.cpp",
     "\t\t.addOptionItem(&Options::Option::GUI_SCALE, minecraft);\n",
     "\t\t.addOptionItem(&Options::Option::GUI_SCALE, minecraft)\n\t\t.addOptionItem(&Options::Option::FIRE_SPREAD, minecraft);\n")

# --- Minecraft.cpp: live-apply the toggle ---
edit("src/client/Minecraft.cpp",
     '#include "../world/level/dimension/AmbientLight.h"\n',
     '#include "../world/level/dimension/AmbientLight.h"\n#include "../world/level/dimension/FireSpread.h"\n')
edit("src/client/Minecraft.cpp",
     "void Minecraft::optionUpdated( const Options::Option* option, bool value ) {\n",
     "void Minecraft::optionUpdated( const Options::Option* option, bool value ) {\n\tif (option == &Options::Option::FIRE_SPREAD) FireSpread::set(value);\n")

# --- AppConstants.h version bump ---
edit("src/AppConstants.h", '#define APP_VERSION_STRING "0.5.26.1"', '#define APP_VERSION_STRING "0.5.26.2"')

# --- lang captions (both trees) ---
for p in ["data/lang/en_US.lang", "project/android/assets/lang/en_US.lang"]:
    src = open(p).read()
    if "options.fireSpread" not in src:
        src = src.replace("options.ambientLight=Ambient Light\n",
                          "options.ambientLight=Ambient Light\noptions.fireSpread=Fire Spread\n", 1)
        open(p, "w").write(src)
        print(f"  {p}: caption added")
    else:
        print(f"  {p}: caption already present")

print("ALL OPTIONS WIRING DONE")