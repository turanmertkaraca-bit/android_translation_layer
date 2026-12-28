#include "generated_headers/android_view_KeyEvent.h"

/* AOSP 4.4 KeyEvent::isSystemKey() (frameworks/native/libs/input/Input.cpp), which is where this Java class's
 * native_isSystemKey()/native_hasDefaultAction() come from, plus the system keys added in newer AOSP releases
 * (KeyEvent.isSystemKey() in frameworks/base/core/java/android/view/KeyEvent.java): recent apps, keyboard
 * backlight and system navigation keys. */
JNIEXPORT jboolean JNICALL Java_android_view_KeyEvent_native_1isSystemKey(JNIEnv *env, jobject this, jint keyCode)
{
	switch (keyCode) {
		case android_view_KeyEvent_KEYCODE_MENU:
		case android_view_KeyEvent_KEYCODE_SOFT_RIGHT:
		case android_view_KeyEvent_KEYCODE_HOME:
		case android_view_KeyEvent_KEYCODE_BACK:
		case android_view_KeyEvent_KEYCODE_CALL:
		case android_view_KeyEvent_KEYCODE_ENDCALL:
		case android_view_KeyEvent_KEYCODE_VOLUME_UP:
		case android_view_KeyEvent_KEYCODE_VOLUME_DOWN:
		case android_view_KeyEvent_KEYCODE_VOLUME_MUTE:
		case android_view_KeyEvent_KEYCODE_MUTE:
		case android_view_KeyEvent_KEYCODE_POWER:
		case android_view_KeyEvent_KEYCODE_HEADSETHOOK:
		case android_view_KeyEvent_KEYCODE_MEDIA_PLAY:
		case android_view_KeyEvent_KEYCODE_MEDIA_PAUSE:
		case android_view_KeyEvent_KEYCODE_MEDIA_PLAY_PAUSE:
		case android_view_KeyEvent_KEYCODE_MEDIA_STOP:
		case android_view_KeyEvent_KEYCODE_MEDIA_NEXT:
		case android_view_KeyEvent_KEYCODE_MEDIA_PREVIOUS:
		case android_view_KeyEvent_KEYCODE_MEDIA_REWIND:
		case android_view_KeyEvent_KEYCODE_MEDIA_RECORD:
		case android_view_KeyEvent_KEYCODE_MEDIA_FAST_FORWARD:
		case android_view_KeyEvent_KEYCODE_MEDIA_AUDIO_TRACK:
		case android_view_KeyEvent_KEYCODE_CAMERA:
		case android_view_KeyEvent_KEYCODE_FOCUS:
		case android_view_KeyEvent_KEYCODE_SEARCH:
		case android_view_KeyEvent_KEYCODE_BRIGHTNESS_DOWN:
		case android_view_KeyEvent_KEYCODE_BRIGHTNESS_UP:
		case android_view_KeyEvent_KEYCODE_APP_SWITCH:
		case android_view_KeyEvent_KEYCODE_RECENT_APPS:
		case android_view_KeyEvent_KEYCODE_KEYBOARD_BACKLIGHT_DOWN:
		case android_view_KeyEvent_KEYCODE_KEYBOARD_BACKLIGHT_UP:
		case android_view_KeyEvent_KEYCODE_KEYBOARD_BACKLIGHT_TOGGLE:
		case android_view_KeyEvent_KEYCODE_SYSTEM_NAVIGATION_UP:
		case android_view_KeyEvent_KEYCODE_SYSTEM_NAVIGATION_DOWN:
		case android_view_KeyEvent_KEYCODE_SYSTEM_NAVIGATION_LEFT:
		case android_view_KeyEvent_KEYCODE_SYSTEM_NAVIGATION_RIGHT:
			return JNI_TRUE;
		default:
			return JNI_FALSE;
	}
}

/* AOSP 4.4 KeyEvent::hasDefaultAction() (frameworks/native/libs/input/Input.cpp) lists the system and media
 * keys that do something when no app handles them. Focus/navigation and editing keys (DPAD_*, TAB, ENTER,
 * DEL, ...) are also treated as having a default action: they move focus, click the focused view or edit text.
 * Unknown keys and plain character keys have no default action. */
JNIEXPORT jboolean JNICALL Java_android_view_KeyEvent_native_1hasDefaultAction(JNIEnv *env, jobject this, jint keyCode)
{
	switch (keyCode) {
		case android_view_KeyEvent_KEYCODE_HOME:
		case android_view_KeyEvent_KEYCODE_BACK:
		case android_view_KeyEvent_KEYCODE_CALL:
		case android_view_KeyEvent_KEYCODE_ENDCALL:
		case android_view_KeyEvent_KEYCODE_VOLUME_UP:
		case android_view_KeyEvent_KEYCODE_VOLUME_DOWN:
		case android_view_KeyEvent_KEYCODE_VOLUME_MUTE:
		case android_view_KeyEvent_KEYCODE_POWER:
		case android_view_KeyEvent_KEYCODE_CAMERA:
		case android_view_KeyEvent_KEYCODE_HEADSETHOOK:
		case android_view_KeyEvent_KEYCODE_MENU:
		case android_view_KeyEvent_KEYCODE_NOTIFICATION:
		case android_view_KeyEvent_KEYCODE_FOCUS:
		case android_view_KeyEvent_KEYCODE_SEARCH:
		case android_view_KeyEvent_KEYCODE_MEDIA_PLAY:
		case android_view_KeyEvent_KEYCODE_MEDIA_PAUSE:
		case android_view_KeyEvent_KEYCODE_MEDIA_PLAY_PAUSE:
		case android_view_KeyEvent_KEYCODE_MEDIA_STOP:
		case android_view_KeyEvent_KEYCODE_MEDIA_NEXT:
		case android_view_KeyEvent_KEYCODE_MEDIA_PREVIOUS:
		case android_view_KeyEvent_KEYCODE_MEDIA_REWIND:
		case android_view_KeyEvent_KEYCODE_MEDIA_RECORD:
		case android_view_KeyEvent_KEYCODE_MEDIA_FAST_FORWARD:
		case android_view_KeyEvent_KEYCODE_MUTE:
		case android_view_KeyEvent_KEYCODE_BRIGHTNESS_DOWN:
		case android_view_KeyEvent_KEYCODE_BRIGHTNESS_UP:
		case android_view_KeyEvent_KEYCODE_MEDIA_AUDIO_TRACK:
		case android_view_KeyEvent_KEYCODE_DPAD_UP:
		case android_view_KeyEvent_KEYCODE_DPAD_DOWN:
		case android_view_KeyEvent_KEYCODE_DPAD_LEFT:
		case android_view_KeyEvent_KEYCODE_DPAD_RIGHT:
		case android_view_KeyEvent_KEYCODE_DPAD_CENTER:
		case android_view_KeyEvent_KEYCODE_DPAD_UP_LEFT:
		case android_view_KeyEvent_KEYCODE_DPAD_DOWN_LEFT:
		case android_view_KeyEvent_KEYCODE_DPAD_UP_RIGHT:
		case android_view_KeyEvent_KEYCODE_DPAD_DOWN_RIGHT:
		case android_view_KeyEvent_KEYCODE_TAB:
		case android_view_KeyEvent_KEYCODE_ENTER:
		case android_view_KeyEvent_KEYCODE_NUMPAD_ENTER:
		case android_view_KeyEvent_KEYCODE_SPACE:
		case android_view_KeyEvent_KEYCODE_DEL:
		case android_view_KeyEvent_KEYCODE_FORWARD_DEL:
		case android_view_KeyEvent_KEYCODE_ESCAPE:
		case android_view_KeyEvent_KEYCODE_PAGE_UP:
		case android_view_KeyEvent_KEYCODE_PAGE_DOWN:
		case android_view_KeyEvent_KEYCODE_MOVE_HOME:
		case android_view_KeyEvent_KEYCODE_MOVE_END:
		case android_view_KeyEvent_KEYCODE_SYSTEM_NAVIGATION_UP:
		case android_view_KeyEvent_KEYCODE_SYSTEM_NAVIGATION_DOWN:
		case android_view_KeyEvent_KEYCODE_SYSTEM_NAVIGATION_LEFT:
		case android_view_KeyEvent_KEYCODE_SYSTEM_NAVIGATION_RIGHT:
			return JNI_TRUE;
		default:
			return JNI_FALSE;
	}
}
