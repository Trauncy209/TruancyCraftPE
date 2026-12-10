#include "Options.h"
#include "OptionStrings.h"
#include "Minecraft.h"
#include "../platform/log.h"
#include "../world/Difficulty.h"
#include "../locale/I18n.h"
#include "../world/level/dimension/AmbientLight.h"
#include "../world/level/dimension/FireSpread.h"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace {
static float clampTouchScale(float value) {
    return std::max(0.0f, std::min(100.0f, value));
}
}
/*static*/
bool Options::debugGl = false;

std::string Options::getCaption(const Option* item) {
	std::string caption = I18n::get(item->getCaptionId());
	if (!caption.empty() && caption[caption.size() - 1] != '<')
		return caption;

	if (item == &Option::LEFT_HANDED) return "Left-Handed Controls";
	if (item == &Option::USE_TOUCHSCREEN) return "Touchscreen Mode";
	if (item == &Option::USE_TOUCH_JOYPAD) return "Touch Joypad";
	if (item == &Option::CLASSIC_CONTROLS) return "Classic Controls";
	if (item == &Option::FOV) return "FOV";
	if (item == &Option::DESTROY_VIBRATION) return "Vibration";
	if (item == &Option::PIXELS_PER_MILLIMETER) return "Touch Scale";
	if (item == &Option::VSYNC) return "VSync";
	if (item == &Option::DEBUG_TICK_SPEED) return "Debug Tick Speed";
	if (item == &Option::DEBUG_MENU) return "Debug Menu";

	std::string id = item->getCaptionId();
	const std::string prefix = "options.";
	if (id.find(prefix) == 0)
		id = id.substr(prefix.size());
	for (size_t i = 0; i < id.size(); ++i) {
		if (id[i] == '.' || id[i] == '_')
			id[i] = ' ';
	}
	if (!id.empty())
		id[0] = toupper((unsigned char)id[0]);
	return id;
}

void Options::initDefaultValues() {
	difficulty = Difficulty::NORMAL;
	hideGui = false;
	thirdPersonView = false;
	renderDebug = false;
	isFlying = false;
	smoothCamera = true;
	fixedCamera = false;
	flySpeed = 1;
	cameraSpeed = 1;
	guiScale = 0;

	useMouseForDigging = false;
	destroyVibration = true;
	isLeftHanded = false;

	isJoyTouchArea = false;
	useClassicControls = false;

	music = 1;
	sound = 1;
	sensitivity = 0.5f;
	fov = 70.0f;
	invertYMouse = false;
	viewDistance = 2;
	bobView = true;
	anaglyph3d = false;
	limitFramerate = false;
	vsync = true;
	fancyGraphics = true;//false;
	ambientOcclusion = false;
	ambientLight = 0.5f;
	fireSpread = true;
	if(minecraft->supportNonTouchScreen())
		useTouchScreen = false;
	else
		useTouchScreen = true;
	pixelsPerMillimeter = 50.0f;
	debugTickSpeed = 1.0f;
	//useMouseForDigging = true;

	//skin     = "Default";
	username = "";
	serverVisible = true;

	keyUp	 = KeyMapping("key.forward", Keyboard::KEY_W);
	keyLeft  = KeyMapping("key.left", Keyboard::KEY_A);
	keyDown  = KeyMapping("key.back", Keyboard::KEY_S);
	keyRight = KeyMapping("key.right", Keyboard::KEY_D);
	keyJump  = KeyMapping("key.jump", Keyboard::KEY_SPACE);
	keyBuild = KeyMapping("key.inventory", Keyboard::KEY_E);
	keySneak = KeyMapping("key.sneak", Keyboard::KEY_LSHIFT);
#ifndef RPI
	keyCraft = KeyMapping("key.crafting", Keyboard::KEY_C);
	keyDrop  = KeyMapping("key.drop", Keyboard::KEY_Q);
	keyChat  = KeyMapping("key.chat", Keyboard::KEY_T);
	keyFog   = KeyMapping("key.fog", Keyboard::KEY_F);
	keyDestroy=KeyMapping("key.destroy", 88); // @todo @fix
	keyUse   = KeyMapping("key.use", Keyboard::KEY_U);
#endif

	//const int Unused = 99999;
	keyMenuNext     = KeyMapping("key.menu.next",     40);
	keyMenuPrevious = KeyMapping("key.menu.previous", 38);
	keyMenuOk       = KeyMapping("key.menu.ok",       13);
	keyMenuCancel   = KeyMapping("key.menu.cancel",   8);

	int k = 0;
	keyMappings[k++] = &keyUp;
	keyMappings[k++] = &keyLeft;
	keyMappings[k++] = &keyDown;
	keyMappings[k++] = &keyRight;
	keyMappings[k++] = &keyJump;
	keyMappings[k++] = &keySneak;
	keyMappings[k++] = &keyDrop;
	keyMappings[k++] = &keyBuild;
	keyMappings[k++] = &keyChat;
	keyMappings[k++] = &keyFog;
	keyMappings[k++] = &keyDestroy;
	keyMappings[k++] = &keyUse;

	keyMappings[k++] = &keyMenuNext;
	keyMappings[k++] = &keyMenuPrevious;
	keyMappings[k++] = &keyMenuOk;
	keyMappings[k++] = &keyMenuCancel;
    keyMappings[k++] = &keyCraft;
    keyPerspective = KeyMapping("key.perspective", Keyboard::KEY_F5);
    keyReleaseMouse = KeyMapping("key.releaseMouse", Keyboard::KEY_O);
    keyPause = KeyMapping("key.pause", Keyboard::KEY_ESCAPE);
    keyMappings[k++] = &keyPerspective;
    keyMappings[k++] = &keyReleaseMouse;
    keyMappings[k++] = &keyPause;
    for (int slot = 0; slot < 9; ++slot) {
        keyHotbar[slot] = KeyMapping("key.hotbar." + std::to_string(slot + 1), '1' + slot);
        keyMappings[k++] = &keyHotbar[slot];
    }
    keySprint = KeyMapping("key.sprint", 17);
    keySwapOffhand = KeyMapping("key.swapOffhand", Keyboard::KEY_G);
    keyMappings[k++] = &keySprint;
    keyMappings[k++] = &keySwapOffhand;

//	"Polymorphism" at it's worst. At least it's better to have it here
//	for now, then to have it spread all around the game code (even if
//	it would be slightly better performance with it inlined. Should
//  probably create separate subclasses (or read from file). @fix @todo.
#if defined(ANDROID) || defined(__APPLE__) || defined(RPI)
    viewDistance = 2;
    thirdPersonView = false;
	useMouseForDigging = false;
	fancyGraphics = false;

	//renderDebug = true;
	#if !defined(RPI) && !defined(ANDROID)
		keyUp.key		= 19;
		keyDown.key		= 20;
		keyLeft.key		= 21;
		keyRight.key	= 22;
		keyJump.key		= 23;
		keyUse.key		= 103;
		keyDestroy.key	= 102;
		keyCraft.key    = 109;

		keyMenuNext.key     = 20;
		keyMenuPrevious.key = 19;
		keyMenuOk.key       = 23;
		keyMenuCancel.key   = 4;
	#endif
#endif
#if defined(PLATFORM_DESKTOP) || defined(RPI)
	sensitivity *= 0.4f;
#endif
#if defined(RPI)
	username = "StevePi";
	useMouseForDigging = true;
#endif
    for (int i = 0; i < KeyMappingCount; ++i) defaultKeys[i] = keyMappings[i]->key;
}

const Options::Option
	Options::Option::MUSIC				 (0, "options.music",		true, false),
	Options::Option::SOUND				 (1, "options.sound",		true, false),
	Options::Option::INVERT_MOUSE		 (2, "options.invertMouse",	false, true),
	Options::Option::SENSITIVITY		 (3, "options.sensitivity",	true, false),
	Options::Option::FOV               	 (4, "options.fov",           	true, false),
	Options::Option::RENDER_DISTANCE	 (5, "options.renderDistance",false, false),
	Options::Option::VIEW_BOBBING		 (6, "options.viewBobbing",	false, true),
	Options::Option::ANAGLYPH			 (7, "options.anaglyph",		false, true),
	Options::Option::LIMIT_FRAMERATE	 (8, "options.limitFramerate",false, true),
	Options::Option::DIFFICULTY			 (9, "options.difficulty",	false, false),
	Options::Option::GRAPHICS			 (10, "options.graphics",		false, true),
	Options::Option::AMBIENT_OCCLUSION	 (11, "options.ao",		false, true),
	Options::Option::GUI_SCALE			 (12, "options.guiScale",	false, false),
	Options::Option::THIRD_PERSON		 (13, "options.thirdperson",	false, true),
    Options::Option::HIDE_GUI			 (14, "options.hidegui",     false, true),
	Options::Option::SERVER_VISIBLE		 (15, "options.servervisible", false, true),
	Options::Option::LEFT_HANDED		 (16, "options.lefthanded", false, true),
	Options::Option::USE_TOUCHSCREEN	 (17, "options.usetouchscreen", false, true),
	Options::Option::USE_TOUCH_JOYPAD	 (18, "options.usetouchpad", false, true),
	Options::Option::CLASSIC_CONTROLS    (19, "options.classiccontrols", false, true),
	Options::Option::DESTROY_VIBRATION   (20, "options.destroyvibration", false, true),
	Options::Option::PIXELS_PER_MILLIMETER(21, "options.pixelspermilimeter", true, false),
	Options::Option::VSYNC               (22, "options.vsync",             false, true),
	Options::Option::DEBUG_TICK_SPEED    (23, "options.debugtickspeed",    true, false),
	Options::Option::DEBUG_MENU          (24, "options.debugmenu",         false, true),
	Options::Option::AMBIENT_LIGHT      (25, "options.ambientLight",      true, false),
	Options::Option::FIRE_SPREAD        (26, "options.fireSpread",        false, true);

/* private */
const float Options::SOUND_MIN_VALUE = 0.0f;
const float Options::SOUND_MAX_VALUE = 1.0f;
const float Options::MUSIC_MIN_VALUE = 0.0f;
const float Options::MUSIC_MAX_VALUE = 1.0f;
const float Options::SENSITIVITY_MIN_VALUE = 0.0f;
const float Options::SENSITIVITY_MAX_VALUE = 1.0f;
const float Options::FOV_MIN_VALUE = 70.0f;
const float Options::FOV_MAX_VALUE = 110.0f;
const float Options::PIXELS_PER_MILLIMETER_MIN_VALUE = 0.0f;
const float Options::PIXELS_PER_MILLIMETER_MAX_VALUE = 100.0f;
const float Options::DEBUG_TICK_SPEED_MIN_VALUE = 1.0f;
const float Options::DEBUG_TICK_SPEED_MAX_VALUE = 20.0f;
const int DIFFICULY_LEVELS[] = {
	Difficulty::PEACEFUL,
	Difficulty::NORMAL
};

/*private*/
const char* Options::RENDER_DISTANCE_NAMES[] = {
	"options.renderDistance.far",
	"options.renderDistance.normal",
	"options.renderDistance.short",
	"options.renderDistance.tiny"
};

/*private*/
const char* Options::DIFFICULTY_NAMES[] = {
	"options.difficulty.peaceful",
	"options.difficulty.easy",
	"options.difficulty.normal",
	"options.difficulty.hard"
};

/*private*/
const char* Options::GUI_SCALE[] = {
	"options.guiScale.auto",
	"options.guiScale.small",
	"options.guiScale.normal",
	"options.guiScale.large",
	"options.guiScale.larger"
};

void Options::update()
{
	viewDistance = 2;
	StringVector optionStrings = optionsFile.getOptionStrings();
	for (unsigned int i = 0; i + 1 < optionStrings.size(); i += 2) {
		const std::string& key = optionStrings[i];
		const std::string& value = optionStrings[i+1];

        //LOGI("reading key: %s (%s)\n", key.c_str(), value.c_str());

		for (int binding = 0; binding < KeyMappingCount; ++binding) {
            if (key == "key_" + keyMappings[binding]->name) {
                char* end = NULL;
                long valueKey = strtol(value.c_str(), &end, 10);
                if (end != value.c_str() && *end == '\0' && valueKey >= 0 && valueKey <= 255)
                    keyMappings[binding]->key = (int)valueKey;
            }
        }
        // Multiplayer
		if (key == OptionStrings::Multiplayer_Username) username = value;
		if (key == OptionStrings::Multiplayer_ServerVisible) readBool(value, serverVisible);

		// Controls
        if (key == OptionStrings::Controls_Sensitivity) {
            float sens;
            if (readFloat(value, sens)) {
                // sens is in range [0,1] with default/center at 0.5 (for aesthetics)
                // We wanna map it to something like [0.3, 0.9] BUT keep 0.5 @ ~0.5...
                sensitivity = 0.3f + std::pow(1.1f * sens, 1.3f) * 0.42f;
            }
        }
		if (key == OptionStrings::Controls_Fov) {
			float parsedFov;
			if (readFloat(value, parsedFov)) {
				fov = std::max(FOV_MIN_VALUE, std::min(FOV_MAX_VALUE, parsedFov));
			}
		}
		if (key == OptionStrings::Controls_InvertMouse) {
			readBool(value, invertYMouse);
		}
		if (key == OptionStrings::Controls_IsLefthanded) {
			readBool(value, isLeftHanded);
		}
        if (key == OptionStrings::Controls_UseTouchScreen) {
            readBool(value, useTouchScreen);
        }
		if (key == OptionStrings::Controls_UseTouchJoypad) {
			readBool(value, isJoyTouchArea);
			if (!minecraft->useTouchscreen())
				isJoyTouchArea = false;
		}
		if (key == OptionStrings::Controls_ModeClassic) {
			readBool(value, useClassicControls);
		}
		if (key == OptionStrings::Controls_TouchScale) {
			if (readFloat(value, pixelsPerMillimeter)) {
				float basePixelsPerMillimeter = minecraft->platform()->getPixelsPerMillimeter();
				if (pixelsPerMillimeter > 100.0f) {
					float guessedPercent = (pixelsPerMillimeter / basePixelsPerMillimeter) * 100.0f;
					pixelsPerMillimeter = guessedPercent;
				}
				pixelsPerMillimeter = clampTouchScale(pixelsPerMillimeter);
			}
		}

		// Feedback
		if (key == OptionStrings::Controls_FeedbackVibration)
			readBool(value, destroyVibration);

		// Graphics
		if (key == OptionStrings::Graphics_Fancy) {
			readBool(value, fancyGraphics);
		}
		if (key == OptionStrings::Graphics_LowQuality) {
			bool isLow;
			readBool(value, isLow);
			if (isLow) {
				viewDistance = 3;
				fancyGraphics = false;
			}
		}
		// Graphics extras
		if (key == OptionStrings::Graphics_RenderDistance) {
			int v;
			if (readInt(value, v)) viewDistance = v & 3;
		}
		if (key == OptionStrings::Graphics_ViewBobbing)
			readBool(value, bobView);
		if (key == OptionStrings::Graphics_Anaglyph)
			readBool(value, anaglyph3d);
		if (key == OptionStrings::Graphics_LimitFramerate)
			readBool(value, limitFramerate);
		if (key == OptionStrings::Graphics_AmbientOcclusion)
			readBool(value, ambientOcclusion);
		if (key == OptionStrings::Graphics_Vsync)
			readBool(value, vsync);
		if (key == OptionStrings::Graphics_AmbientLight) {
			if (readFloat(value, ambientLight)) AmbientLight::set(ambientLight);
		}
		if (key == OptionStrings::Graphics_GUIScale) {
			int v;
			if (readInt(value, v)) guiScale = v % 5;
		}
		if (key == OptionStrings::Audio_Music)
			readFloat(value, music);
		if (key == OptionStrings::Audio_Sound)
			readFloat(value, sound);
		// Game
		if (key == OptionStrings::Game_ThirdPerson)
			readBool(value, thirdPersonView);
		if (key == OptionStrings::Game_HideGui)
			readBool(value, hideGui);
		if (key == OptionStrings::Game_DebugMenu)
			readBool(value, renderDebug);
		if (key == OptionStrings::Game_FireSpread) {
			readBool(value, fireSpread);
			FireSpread::set(fireSpread);
		}
		if (key == OptionStrings::Game_DebugTickSpeed) {
			if (readFloat(value, debugTickSpeed)) {
				if (debugTickSpeed < DEBUG_TICK_SPEED_MIN_VALUE) debugTickSpeed = DEBUG_TICK_SPEED_MIN_VALUE;
				if (debugTickSpeed > DEBUG_TICK_SPEED_MAX_VALUE) debugTickSpeed = DEBUG_TICK_SPEED_MAX_VALUE;
			}
		}
		if (key == OptionStrings::Game_DifficultyLevel) {
			readInt(value, difficulty);
			// Only support peaceful and normal right now
			if (difficulty != Difficulty::PEACEFUL && difficulty != Difficulty::NORMAL)
				difficulty = Difficulty::NORMAL;
		}
	}

#ifdef __APPLE__
//    if (minecraft->isSuperFast()) {
//        viewDistance = (viewDistance>0)? --viewDistance : 0;
//    }
//    LOGI("Is this card super fast?: %d\n", viewDistance);
#endif

    //LOGI("Lefty is: %d\n", isLeftHanded);
}

void Options::load()
{
	int a = 0;
	//try {
	//    if (!optionsFile.exists()) return;
	//    BufferedReader br = /*new*/ BufferedReader(/*new*/ FileReader(optionsFile));
	//    std::string line = "";
	//    while ((line = br.readLine()) != NULL) {
	//        std::string[] cmds = line.split(":");
	//        if (cmds[0].equals("music")) music = readFloat(cmds[1]);
	//        if (cmds[0].equals("sound")) sound = readFloat(cmds[1]);
	//        if (cmds[0].equals("mouseSensitivity")) sensitivity = readFloat(cmds[1]);
	//        if (cmds[0].equals("invertYMouse")) invertYMouse = cmds[1].equals("true");
	//        if (cmds[0].equals("viewDistance")) viewDistance = Integer.parseInt(cmds[1]);
	//        if (cmds[0].equals("guiScale")) guiScale = Integer.parseInt(cmds[1]);
	//        if (cmds[0].equals("bobView")) bobView = cmds[1].equals("true");
	//        if (cmds[0].equals("anaglyph3d")) anaglyph3d = cmds[1].equals("true");
	//        if (cmds[0].equals("limitFramerate")) limitFramerate = cmds[1].equals("true");
	//        if (cmds[0].equals("difficulty")) difficulty = Integer.parseInt(cmds[1]);
	//        if (cmds[0].equals("fancyGraphics")) fancyGraphics = cmds[1].equals("true");
	//        if (cmds[0].equals("ao")) ambientOcclusion = cmds[1].equals("true");
	//        if (cmds[0].equals("skin")) skin = cmds[1];
	//        if (cmds[0].equals("lastServer") && cmds.length >= 2) lastMpIp = cmds[1];

	//        for (int i = 0; i < keyMappings.length; i++) {
	//            if (cmds[0].equals("key_" + keyMappings[i].name)) {
	//                keyMappings[i].key = Integer.parseInt(cmds[1]);
	//            }
	//        }
	//    }
	//    br.close();
	//} catch (Exception e) {
	//    System.out.println("Failed to load options");
	//    e.printStackTrace();
	//}
}

void Options::save()
{
	StringVector stringVec;
    for (int i = 0; i < KeyMappingCount; ++i)
        addOptionToSaveOutput(stringVec, "key_" + keyMappings[i]->name, keyMappings[i]->key);
	// Login
	addOptionToSaveOutput(stringVec, OptionStrings::Multiplayer_Username, username);
	// Game
	addOptionToSaveOutput(stringVec, OptionStrings::Multiplayer_ServerVisible, serverVisible);
	addOptionToSaveOutput(stringVec, OptionStrings::Game_DifficultyLevel, difficulty);
	addOptionToSaveOutput(stringVec, OptionStrings::Game_ThirdPerson, thirdPersonView);
	addOptionToSaveOutput(stringVec, OptionStrings::Game_HideGui, hideGui);
	addOptionToSaveOutput(stringVec, OptionStrings::Game_DebugMenu, renderDebug);
	addOptionToSaveOutput(stringVec, OptionStrings::Game_DebugTickSpeed, debugTickSpeed);
	addOptionToSaveOutput(stringVec, OptionStrings::Game_FireSpread, fireSpread);

	// Input
	addOptionToSaveOutput(stringVec, OptionStrings::Controls_InvertMouse, invertYMouse);
	addOptionToSaveOutput(stringVec, OptionStrings::Controls_Sensitivity, sensitivity);
	addOptionToSaveOutput(stringVec, OptionStrings::Controls_Fov, fov);
	addOptionToSaveOutput(stringVec, OptionStrings::Controls_IsLefthanded, isLeftHanded);
	addOptionToSaveOutput(stringVec, OptionStrings::Controls_UseTouchScreen, useTouchScreen);
	addOptionToSaveOutput(stringVec, OptionStrings::Controls_UseTouchJoypad, isJoyTouchArea);
	addOptionToSaveOutput(stringVec, OptionStrings::Controls_ModeClassic, useClassicControls);
	addOptionToSaveOutput(stringVec, OptionStrings::Controls_TouchScale, pixelsPerMillimeter);
	addOptionToSaveOutput(stringVec, OptionStrings::Controls_FeedbackVibration, destroyVibration);
	addOptionToSaveOutput(stringVec, OptionStrings::Graphics_Fancy, fancyGraphics);
	addOptionToSaveOutput(stringVec, OptionStrings::Graphics_RenderDistance, viewDistance);
	addOptionToSaveOutput(stringVec, OptionStrings::Graphics_ViewBobbing, bobView);
	addOptionToSaveOutput(stringVec, OptionStrings::Graphics_Anaglyph, anaglyph3d);
	addOptionToSaveOutput(stringVec, OptionStrings::Graphics_LimitFramerate, limitFramerate);
	addOptionToSaveOutput(stringVec, OptionStrings::Graphics_AmbientOcclusion, ambientOcclusion);
	addOptionToSaveOutput(stringVec, OptionStrings::Graphics_AmbientLight, ambientLight);
	addOptionToSaveOutput(stringVec, OptionStrings::Graphics_Vsync, vsync);
	addOptionToSaveOutput(stringVec, OptionStrings::Graphics_GUIScale, guiScale);
	addOptionToSaveOutput(stringVec, OptionStrings::Audio_Music, music);
	addOptionToSaveOutput(stringVec, OptionStrings::Audio_Sound, sound);
//
// 	static const Option MUSIC;
// 	static const Option SOUND;
// 	static const Option INVERT_MOUSE;
// 	static const Option SENSITIVITY;
// 	static const Option RENDER_DISTANCE;
// 	static const Option VIEW_BOBBING;
// 	static const Option ANAGLYPH;
// 	static const Option LIMIT_FRAMERATE;
// 	static const Option DIFFICULTY;
// 	static const Option GRAPHICS;
// 	static const Option AMBIENT_OCCLUSION;
// 	static const Option GUI_SCALE;
//
// 	static const Option THIRD_PERSON;
// 	static const Option HIDE_GUI;
	//try {
	//    PrintWriter pw = /*new*/ PrintWriter(/*new*/ FileWriter(optionsFile));

	//    pw.println("music:" + music);
	//    pw.println("sound:" + sound);
	//    pw.println("invertYMouse:" + invertYMouse);
	//    pw.println("mouseSensitivity:" + sensitivity);
	//    pw.println("viewDistance:" + viewDistance);
	//    pw.println("guiScale:" + guiScale);
	//    pw.println("bobView:" + bobView);
	//    pw.println("anaglyph3d:" + anaglyph3d);
	//    pw.println("limitFramerate:" + limitFramerate);
	//    pw.println("difficulty:" + difficulty);
	//    pw.println("fancyGraphics:" + fancyGraphics);
	//    pw.println("ao:" + ambientOcclusion);
	//    pw.println("skin:" + skin);
	//    pw.println("lastServer:" + lastMpIp);

	//    for (int i = 0; i < keyMappings.length; i++) {
	//        pw.println("key_" + keyMappings[i].name + ":" + keyMappings[i].key);
	//    }

	//    pw.close();
	//} catch (Exception e) {
	//    System.out.println("Failed to save options");
	//    e.printStackTrace();
	//}
	optionsFile.save(stringVec);
}
void Options::addOptionToSaveOutput(StringVector& stringVector, std::string name, bool boolValue) {
	std::stringstream ss;
	ss << name << ":" << boolValue;
	stringVector.push_back(ss.str());
}
void Options::addOptionToSaveOutput(StringVector& stringVector, std::string name, float floatValue) {
	std::stringstream ss;
	ss << name << ":" << floatValue;
	stringVector.push_back(ss.str());
}
void Options::addOptionToSaveOutput(StringVector& stringVector, std::string name, int intValue) {
	std::stringstream ss;
	ss << name << ":" << intValue;
	stringVector.push_back(ss.str());
}
void Options::addOptionToSaveOutput(StringVector& stringVector, std::string name, const std::string& strValue) {
	stringVector.push_back(name + ":" + strValue);
}

std::string Options::getMessage( const Option* item )
{
	std::string caption = getCaption(item) + ": ";

	if (item->isProgress()) {
		float progressValue = getProgressValue(item);

		if (item == &Option::SENSITIVITY) {
			if (progressValue <= SENSITIVITY_MIN_VALUE)
				return caption + I18n::get("options.sensitivity.min");
			if (progressValue >= SENSITIVITY_MAX_VALUE)
				return caption + I18n::get("options.sensitivity.max");
			return caption + std::to_string((int)(progressValue * 200.0f)) + "%";
		}

		if (item == &Option::FOV) {
			if (progressValue <= FOV_MIN_VALUE)
				return caption + I18n::get("options.fov.min");
			if (progressValue >= FOV_MAX_VALUE)
				return caption + I18n::get("options.fov.max");
			return caption + std::to_string((int)progressValue);
		}

		if (item == &Option::PIXELS_PER_MILLIMETER) {
			int percent = (int)(clampTouchScale(progressValue) + 0.5f);
			return caption + std::to_string(percent) + "%";
		}

		if (item == &Option::DEBUG_TICK_SPEED) {
			return caption + std::to_string((int)(progressValue + 0.5f)) + "x";
		}

		if (progressValue <= 0.0f)
			return caption + I18n::get("options.off");
		return caption + std::to_string((int)(progressValue * 100.0f)) + "%";
	}

	if (item->isBoolean())
		return caption + I18n::get(getBooleanValue(item) ? "options.on" : "options.off");

	if (item == &Option::RENDER_DISTANCE)
		return caption + I18n::get(RENDER_DISTANCE_NAMES[viewDistance]);
	if (item == &Option::DIFFICULTY)
		return caption + I18n::get(DIFFICULTY_NAMES[difficulty]);
	if (item == &Option::GUI_SCALE)
		return caption + I18n::get(GUI_SCALE[guiScale]);
	if (item == &Option::GRAPHICS)
		return caption + I18n::get(fancyGraphics ? "options.graphics.fancy" : "options.graphics.fast");

	return caption;
}

/*static*/
bool Options::readFloat(const std::string& string, float& value) {
	if (string == "true" || string == "YES")  { value = 1; return true; }
	if (string == "false" || string == "NO") { value = 0; return true; }
#ifdef _WIN32
	if (sscanf_s(string.c_str(), "%f", &value))
		return true;
#else
	if (sscanf(string.c_str(), "%f", &value))
		return true;
#endif
	return false;
}

/*static*/
bool Options::readInt(const std::string& string, int& value) {
	if (string == "true" || string == "YES")  { value = 1; return true; }
	if (string == "false" || string == "NO") { value = 0; return true; }
#ifdef _WIN32
	if (sscanf_s(string.c_str(), "%d", &value))
		return true;
#else
	if (sscanf(string.c_str(), "%d", &value))
		return true;
#endif
	return false;
}

/*static*/
bool Options::readBool(const std::string& string, bool& value) {
	std::string s = Util::stringTrim(string);
	if (string == "true" || string == "1" || string == "YES")  { value = true;  return true; }
	if (string == "false" || string == "0" || string == "NO") { value = false; return true; }
	return false;
}

void Options::notifyOptionUpdate( const Option* option, bool value ) {
	minecraft->optionUpdated(option, value);
}

void Options::notifyOptionUpdate( const Option* option, float value ) {
	minecraft->optionUpdated(option, value);
}

void Options::notifyOptionUpdate( const Option* option, int value ) {
	minecraft->optionUpdated(option, value);
}

std::string Options::getKeyDescription(int i) {
    static const char* labels[] = {"Forward", "Left", "Back", "Right", "Jump", "Sneak", "Drop item", "Inventory", "Chat", "Render distance", "Attack / break", "Use / place", "Menu next", "Menu previous", "Menu select", "Menu back", "Crafting", "Camera view", "Release pointer", "Pause", "Hotbar 1", "Hotbar 2", "Hotbar 3", "Hotbar 4", "Hotbar 5", "Hotbar 6", "Hotbar 7", "Hotbar 8", "Hotbar 9", "Sprint", "Swap hands"};
    return i >= 0 && i < KeyMappingCount ? labels[i] : "";
}
std::string Options::getKeyMessage(int i) {
    if (i < 0 || i >= KeyMappingCount) return "";
    int key = keyMappings[i]->key;
    if (!key) return "Unbound";
    if (key >= 'A' && key <= 'Z' || key >= '0' && key <= '9') return std::string(1, (char)key);
    if (key >= Keyboard::KEY_F1 && key <= Keyboard::KEY_F12) return "F" + std::to_string(key - Keyboard::KEY_F1 + 1);
    switch (key) {
    case 8: return "Backspace"; case 9: return "Tab"; case 10: return "Shift";
    case 13: return "Enter"; case 17: return "Ctrl"; case 18: return "Alt"; case 27: return "Escape"; case 32: return "Space";
    case 33: return "Page up"; case 34: return "Page down"; case 35: return "End"; case 36: return "Home"; case 46: return "Delete";
    case 106:return "Num *";case 107:return "Num +";case 109:return "Num -";case 110:return "Num .";case 111:return "Num /";
    case 188: return ",";case 190: return ".";case 192: return "`";case 189: return "-";case 187: return "=";case 219: return "[";case 221: return "]";case 220: return "\\";case 186: return ";";case 222: return "\"";case 191: return "/";
    case 37: return "Left arrow"; case 38: return "Up arrow";
    case 39: return "Right arrow"; case 40: return "Down arrow";
    }
    return "Key " + std::to_string(key);
}
int Options::keyConflict(int index, int key) const {
    if (!key || index < 0 || index >= KeyMappingCount) return -1;
    // Menu navigation and gameplay are separate contexts.
    bool menu = index >= 12 && index <= 15;
    for (int i = 0; i < KeyMappingCount; ++i) {
        if (i != index && menu == (i >= 12 && i <= 15) && keyMappings[i]->key == key) return i;
    }
    return -1;
}
void Options::resetKeys() {
    for (int i = 0; i < KeyMappingCount; ++i) keyMappings[i]->key = defaultKeys[i];
    save();
}
