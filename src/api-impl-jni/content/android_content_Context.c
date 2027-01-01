#define _GNU_SOURCE

#include <gio/gunixinputstream.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>
#include <math.h>
#include <string.h>

#include "portal-email.h"
#include "portal-openuri.h"
#include "unifiedpush-connector.h"
#include "unifiedpush-distributor.h"

#include "../defines.h"
#include "../util.h"

#include "../generated_headers/android_content_Context.h"

#include "android_content_Context.h"
#include "../app/android_app_Activity.h"
#include "../views/android_view_Display.h"
#include "../widgets/WrapperWidget.h"

/* the main thread that runs GTK and the Java main looper (android_os_MessageQueue.c) */
extern GThread *main_thread_id;

static void apply_monitor_size_to_config(int geometry_width, int geometry_height, jobject configuration)
{
	JNIEnv *env = get_jni_env();
	if (!configuration)
		configuration = _GET_STATIC_OBJ_FIELD(_CACHED_CLASS(Context), "sys_config", "Landroid/content/res/Configuration;");

	/* like Android, the screen size the app sees is the size of its window (which the window size
	 * option sets, and which DisplayMetrics reports as well), at most the monitor's size; without
	 * it, the w<N>dp resources of the monitor width were used in a narrow window */
	jclass display = (*env)->FindClass(env, "android/view/Display");
	int window_width = (*env)->GetStaticIntField(env, display, _STATIC_FIELD_ID(display, "window_width", "I"));
	int window_height = (*env)->GetStaticIntField(env, display, _STATIC_FIELD_ID(display, "window_height", "I"));
	int logical_display_width = 0, logical_display_height = 0;
	gboolean rotated_display = activity_orientation_logical_display_size(&logical_display_width, &logical_display_height);
	int display_width = rotated_display ? logical_display_width : geometry_width;
	int display_height = rotated_display ? logical_display_height : geometry_height;
	int screen_width_dp = window_width > 0 ? MIN(window_width, display_width) : display_width;
	int screen_height_dp = window_height > 0 ? MIN(window_height, display_height) : display_height;
	_SET_INT_FIELD(configuration, "screenWidthDp", screen_width_dp);
	_SET_INT_FIELD(configuration, "screenHeightDp", screen_height_dp);
	/* TaskFragment.computeConfigResourceOverrides(): the orientation follows the window's screen size,
	 * without it no -port/-land resources match */
	_SET_INT_FIELD(configuration, "orientation", screen_width_dp <= screen_height_dp ? /*ORIENTATION_PORTRAIT*/ 1 : /*ORIENTATION_LANDSCAPE*/ 2);
	/* without it, no resources with an sw<N>dp qualifier match, which tablet layouts rely on; like
	 * TaskFragment.computeConfigResourceOverrides() for a floating (freeform) task, it is the smaller
	 * side of the window, not of the monitor: a phone-sized window gets the phone resources */
	_SET_INT_FIELD(configuration, "smallestScreenWidthDp", MIN(screen_width_dp, screen_height_dp));
	/* the size and long bits from the window's screen size as for the other sizes, like
	 * TaskFragment.computeConfigResourceOverrides() (Configuration.reduceScreenLayout()); the layout
	 * direction bits come from the locale (Configuration.setLayoutDirection()) and are kept */
	jclass config_class = (*env)->GetObjectClass(env, configuration);
	jint screen_layout = (*env)->CallStaticIntMethod(env, config_class, _STATIC_METHOD(config_class, "resetScreenLayout", "(I)I"), _GET_INT_FIELD(configuration, "screenLayout"));
	screen_layout = (*env)->CallStaticIntMethod(env, config_class, _STATIC_METHOD(config_class, "reduceScreenLayout", "(III)I"), screen_layout,
	                                            MAX(screen_width_dp, screen_height_dp), MIN(screen_width_dp, screen_height_dp));
	_SET_INT_FIELD(configuration, "screenLayout", screen_layout);
}

/* main thread only: GTK/GDK monitor geometry and the Java configuration it updates */
static void monitor_changed_cb(GdkSurface *surface, GdkMonitor *monitor, jobject configuration)
{
	if (!monitor)
		return;
	GdkRectangle geometry;
	gdk_monitor_get_geometry(monitor, &geometry);
	apply_monitor_size_to_config(geometry.width, geometry.height, configuration);
}

/* The appearance of the desktop, from the XDG settings portal (namespace org.freedesktop.appearance) and
 * followed while the app runs, like the system settings on Android: color-scheme is the night mode
 * (UiModeManagerService: UI_MODE_NIGHT_YES for dark, otherwise NO), contrast the contrast level
 * (UiModeManager.getContrast(): 1 for high contrast) and accent-color the color the Material You palettes
 * are made from (android.atl.ATLThemeOverlay; out of range: none). Without the portal, GTK's
 * gtk-application-prefer-dark-theme decides, otherwise it is light. */
/* protected by appearance_state_lock: GDBus callbacks may run on a worker that iterates the default main
 * context, while Context native methods may read the values on another thread */
static GMutex appearance_state_lock;
static GCond appearance_state_cond;
static guint32 color_scheme = 0; // 0: no preference, 1: prefer dark, 2: prefer light
static guint32 contrast = 0;     // 0: no preference, 1: high contrast
static guint32 accent_color = 0; // ARGB, 0: none
static gboolean appearance_from_portal = FALSE;
/* incremented whenever the desired appearance changes, so an older snapshot cannot overwrite newer
 * applied state */
static guint64 appearance_state_generation = 0;

/* incremented for each key a SettingChanged signal updated; the reply of the initial ReadAll is older than
 * any signal received after it was sent, so it must not overwrite the keys that changed while it was in
 * flight */
enum {
	APPEARANCE_COLOR_SCHEME,
	APPEARANCE_CONTRAST,
	APPEARANCE_ACCENT_COLOR,
	APPEARANCE_KEY_COUNT,
};
static guint64 appearance_key_seq[APPEARANCE_KEY_COUNT];

/* last successfully read appearance, in the user's cache (not per app): applied at start before the portal
 * answers, so a warm start does not wait for it */
#define APPEARANCE_CACHE_DIR  "atl"
#define APPEARANCE_CACHE_FILE "appearance.ini"
#define APPEARANCE_RETRY_TIMEOUT_MS 20

static GMutex appearance_cache_lock;
/* protected by appearance_state_lock */
static gboolean appearance_cache_loading = FALSE;
static gboolean appearance_cache_loaded = FALSE;
static gboolean appearance_portal_started = FALSE;
static GDBusConnection *appearance_bus = NULL;
/* Asynchronous appearance changes may arrive while the app is still starting (Context's class initializer can
 * run on a worker thread): they are applied once main.c says the Application is created. */
static gboolean appearance_ready = FALSE;
static gboolean appearance_pending = FALSE;
static guint32 appearance_applied_night = 0;
static jfloat appearance_applied_contrast = 0;
static guint32 appearance_applied_accent = 0;
static guint64 appearance_applied_generation = 0;

/* coalesced Java/JNI appearance update, applied on the main thread with the latest portal state; protected
 * by appearance_state_lock */
struct appearance_change {
	gboolean pending;
	gboolean colors;
	jint night;
	jfloat contrast;
	guint32 accent;
	guint64 generation;
};
static struct appearance_change appearance_pending_change;
static gboolean appearance_change_scheduled = FALSE;

/* Context's native methods can run on a worker thread (when Context is first initialized there), while GTK and GDK
 * objects belong to the main thread. This snapshot of the state they need is taken and refreshed through
 * main-context idle handlers only; other threads read the last snapshot instead of calling GTK/GDK. */
struct appearance_gtk_snapshot {
	gboolean initialized; /* TRUE only once a display monitor with a usable geometry was observed */
	gboolean dark;
	gboolean keyboard;
	gint monitor_width;
	gint monitor_height;
	gdouble max_scale;
};
/* fallback geometry for an off-main caller before the main thread observed a monitor */
#define APPEARANCE_FALLBACK_MONITOR_WIDTH 1280
#define APPEARANCE_FALLBACK_MONITOR_HEIGHT 800
static GMutex appearance_gtk_snapshot_lock;
static struct appearance_gtk_snapshot appearance_gtk_snapshot;
static gboolean appearance_gtk_snapshot_scheduled;
static gboolean appearance_gtk_snapshot_fallback_used;
static gboolean appearance_config_update_pending;
static gboolean appearance_settings_hooked;
static gboolean appearance_display_hooked;
static gboolean appearance_seat_hooked;

static gboolean appearance_on_main_thread(void)
{
	/* main_thread_id is assigned by prepare_main_looper() during startup. Before that, do not guess from
	 * default-context ownership: a worker iterating the context must not be mistaken for main and touch
	 * GTK; early callers defer to the main loop instead. */
	return main_thread_id != NULL && g_thread_self() == main_thread_id;
}

static void appearance_snapshot_apply_fallback(struct appearance_gtk_snapshot *snapshot)
{
	if (snapshot->monitor_width <= 0)
		snapshot->monitor_width = APPEARANCE_FALLBACK_MONITOR_WIDTH;
	if (snapshot->monitor_height <= 0)
		snapshot->monitor_height = APPEARANCE_FALLBACK_MONITOR_HEIGHT;
	if (snapshot->max_scale <= 0)
		snapshot->max_scale = 1.0;
}

/* the runtime configuration was first built with the fallback geometry: now that a main-thread refresh observed
 * the real monitor, give the Java configuration and resources the new geometry */
static void appearance_update_config_from_snapshot_on_main(void)
{
	if (!appearance_on_main_thread())
		return;
	struct appearance_gtk_snapshot snapshot;
	g_mutex_lock(&appearance_gtk_snapshot_lock);
	snapshot = appearance_gtk_snapshot;
	g_mutex_unlock(&appearance_gtk_snapshot_lock);
	if (!snapshot.initialized)
		return;
	JNIEnv *env = get_jni_env();
	jclass config_class = (*env)->FindClass(env, "android/content/res/Configuration");
	if (!config_class || (*env)->ExceptionCheck(env)) {
		(*env)->ExceptionClear(env);
		if (config_class)
			(*env)->DeleteLocalRef(env, config_class);
		return;
	}
	jmethodID copy_ctor = (*env)->GetMethodID(env, config_class, "<init>", "(Landroid/content/res/Configuration;)V");
	jmethodID diff_method = (*env)->GetMethodID(env, config_class, "diff", "(Landroid/content/res/Configuration;)I");
	if (!copy_ctor || !diff_method || (*env)->ExceptionCheck(env)) {
		(*env)->ExceptionClear(env);
		(*env)->DeleteLocalRef(env, config_class);
		return;
	}
	jobject sys_config = _GET_STATIC_OBJ_FIELD(_CACHED_CLASS(Context), "sys_config", "Landroid/content/res/Configuration;");
	jobject new_config = sys_config && !(*env)->ExceptionCheck(env)
	                         ? (*env)->NewObject(env, config_class, copy_ctor, sys_config)
	                         : NULL;
	if (!new_config || (*env)->ExceptionCheck(env)) {
		(*env)->ExceptionClear(env);
		if (new_config)
			(*env)->DeleteLocalRef(env, new_config);
		if (sys_config)
			(*env)->DeleteLocalRef(env, sys_config);
		(*env)->DeleteLocalRef(env, config_class);
		return;
	}
	apply_monitor_size_to_config(snapshot.monitor_width, snapshot.monitor_height, new_config);
	jint diff = 0;
	if (!(*env)->ExceptionCheck(env))
		diff = (*env)->CallIntMethod(env, sys_config, diff_method, new_config);
	if ((*env)->ExceptionCheck(env)) {
		(*env)->ExceptionDescribe(env);
		(*env)->ExceptionClear(env);
		(*env)->DeleteLocalRef(env, new_config);
		(*env)->DeleteLocalRef(env, sys_config);
		(*env)->DeleteLocalRef(env, config_class);
		return;
	}
	/* ActivityThread.handleConfigurationChanged(): sys_config.setTo(), Resources and Application get the new
	 * configuration; a no-op if sys_config was already updated in C, in which case the Resources update is
	 * forced below */
	jclass activity_thread = (*env)->FindClass(env, "android/app/ActivityThread");
	jmethodID handle_config = activity_thread && !(*env)->ExceptionCheck(env)
	                              ? (*env)->GetStaticMethodID(env, activity_thread, "handleConfigurationChanged", "(Landroid/content/Configuration;)V")
	                              : NULL;
	if (handle_config && !(*env)->ExceptionCheck(env)) {
		(*env)->CallStaticVoidMethod(env, activity_thread, handle_config, new_config);
		if ((*env)->ExceptionCheck(env)) {
			(*env)->ExceptionDescribe(env);
			(*env)->ExceptionClear(env);
		}
	} else {
		(*env)->ExceptionClear(env);
	}
	if (diff == 0) {
		jclass loaded_app = (*env)->FindClass(env, "android/atl/ATLLoadedApp");
		jmethodID apply_config = loaded_app && !(*env)->ExceptionCheck(env)
		                             ? (*env)->GetStaticMethodID(env, loaded_app, "applyConfigurationToResources", "(Landroid/content/Configuration;)V")
		                             : NULL;
		if (apply_config && !(*env)->ExceptionCheck(env)) {
			(*env)->CallStaticVoidMethod(env, loaded_app, apply_config, sys_config);
			if ((*env)->ExceptionCheck(env)) {
				(*env)->ExceptionDescribe(env);
				(*env)->ExceptionClear(env);
			}
		} else {
			(*env)->ExceptionClear(env);
		}
		if (loaded_app)
			(*env)->DeleteLocalRef(env, loaded_app);
	}
	if (activity_thread)
		(*env)->DeleteLocalRef(env, activity_thread);
	(*env)->DeleteLocalRef(env, new_config);
	(*env)->DeleteLocalRef(env, sys_config);
	(*env)->DeleteLocalRef(env, config_class);
	activity_ensure_configuration();
}

/* called on the main thread after a refresh: if a fallback was handed out before and the real geometry is now
 * known, propagate it to the runtime configuration */
static void appearance_flush_snapshot_config_update_on_main(void)
{
	if (!appearance_on_main_thread())
		return;
	g_mutex_lock(&appearance_gtk_snapshot_lock);
	gboolean update = appearance_gtk_snapshot.initialized && appearance_gtk_snapshot_fallback_used;
	if (update)
		appearance_gtk_snapshot_fallback_used = FALSE;
	g_mutex_unlock(&appearance_gtk_snapshot_lock);
	if (!update)
		return;
	g_mutex_lock(&appearance_state_lock);
	gboolean ready = appearance_ready;
	if (!ready)
		appearance_config_update_pending = TRUE;
	g_mutex_unlock(&appearance_state_lock);
	if (!ready)
		return;
	appearance_update_config_from_snapshot_on_main();
}

static gboolean appearance_gtk_settings_dark(void)
{
	GtkSettings *settings = gtk_settings_get_default();
#if GTK_CHECK_VERSION(4, 20, 0)
	/* gtk-application-prefer-dark-theme is deprecated in GTK 4.20 and warns when accessed */
	int scheme = 0; /* GTK_INTERFACE_COLOR_SCHEME_UNSUPPORTED */
	if (settings)
		g_object_get(settings, "gtk-interface-color-scheme", &scheme, NULL);
	return scheme == 2 /* GTK_INTERFACE_COLOR_SCHEME_DARK */;
#else
	gboolean dark = FALSE;
	if (settings)
		g_object_get(settings, "gtk-application-prefer-dark-theme", &dark, NULL);
	return dark;
#endif
}

/* main thread only */
static void appearance_refresh_gtk_snapshot_on_main(void)
{
	if (!appearance_on_main_thread())
		return;
	struct appearance_gtk_snapshot snapshot = {0};
	gboolean have_monitor = FALSE;
	snapshot.dark = appearance_gtk_settings_dark();
	snapshot.max_scale = 1.0;
	GdkDisplay *display = gdk_display_get_default();
	if (display) {
		GListModel *monitors = gdk_display_get_monitors(display);
		if (monitors) {
			guint n_monitors = g_list_model_get_n_items(monitors);
			for (guint i = 0; i < n_monitors; i++) {
				GdkMonitor *monitor = g_list_model_get_item(monitors, i);
				if (!monitor)
					continue;
				if (!have_monitor) {
					GdkRectangle geometry = {0};
					gdk_monitor_get_geometry(monitor, &geometry);
					if (geometry.width > 0 && geometry.height > 0) {
						snapshot.monitor_width = geometry.width;
						snapshot.monitor_height = geometry.height;
						have_monitor = TRUE;
					}
				}
				double scale = gdk_monitor_get_scale(monitor);
				if (scale > snapshot.max_scale)
					snapshot.max_scale = scale;
				g_object_unref(monitor);
			}
		}
		GdkSeat *seat = gdk_display_get_default_seat(display);
		snapshot.keyboard = seat && (gdk_seat_get_capabilities(seat) & GDK_SEAT_CAPABILITY_KEYBOARD);
	}
	snapshot.initialized = have_monitor;
	g_mutex_lock(&appearance_gtk_snapshot_lock);
	appearance_gtk_snapshot = snapshot;
	g_mutex_unlock(&appearance_gtk_snapshot_lock);
}

static void appearance_gtk_settings_changed(GObject *settings, GParamSpec *pspec, gpointer user_data)
{
	(void)settings;
	(void)user_data;
	if (!pspec)
		return;
	if (!strcmp(pspec->name, "gtk-application-prefer-dark-theme") || !strcmp(pspec->name, "gtk-interface-color-scheme")) {
		appearance_refresh_gtk_snapshot_on_main();
		appearance_flush_snapshot_config_update_on_main();
	}
}

static void appearance_gtk_display_state_changed(GObject *object, GParamSpec *pspec, gpointer user_data)
{
	(void)object;
	(void)pspec;
	(void)user_data;
	appearance_refresh_gtk_snapshot_on_main();
	appearance_flush_snapshot_config_update_on_main();
}

/* main thread only */
static void appearance_hook_monitors_on_main(GListModel *monitors)
{
	guint n_monitors = g_list_model_get_n_items(monitors);
	for (guint i = 0; i < n_monitors; i++) {
		GdkMonitor *monitor = g_list_model_get_item(monitors, i);
		if (!monitor)
			continue;
		if (!g_object_get_data(G_OBJECT(monitor), "atl-appearance-hook")) {
			g_object_set_data(G_OBJECT(monitor), "atl-appearance-hook", GINT_TO_POINTER(1));
			g_signal_connect(monitor, "notify", G_CALLBACK(appearance_gtk_display_state_changed), NULL);
		}
		g_object_unref(monitor);
	}
}

static void appearance_gtk_monitors_changed(GListModel *monitors, guint position, guint removed, guint added, gpointer user_data)
{
	(void)position;
	(void)removed;
	(void)added;
	(void)user_data;
	appearance_hook_monitors_on_main(monitors);
	appearance_refresh_gtk_snapshot_on_main();
	appearance_flush_snapshot_config_update_on_main();
}

/* main thread only */
static void appearance_hook_gtk_state_on_main(void)
{
	if (!appearance_on_main_thread())
		return;
	if (!appearance_settings_hooked) {
		GtkSettings *settings = gtk_settings_get_default();
		if (settings) {
			g_signal_connect(settings, "notify", G_CALLBACK(appearance_gtk_settings_changed), NULL);
			appearance_settings_hooked = TRUE;
		}
	}
	if (!appearance_display_hooked) {
		GdkDisplay *display = gdk_display_get_default();
		if (display) {
			GListModel *monitors = gdk_display_get_monitors(display);
			if (monitors) {
				g_signal_connect(monitors, "items-changed", G_CALLBACK(appearance_gtk_monitors_changed), NULL);
				appearance_hook_monitors_on_main(monitors);
			}
			g_signal_connect(display, "notify", G_CALLBACK(appearance_gtk_display_state_changed), NULL);
			appearance_display_hooked = TRUE;
		}
	}
	if (!appearance_seat_hooked) {
		GdkDisplay *display = gdk_display_get_default();
		GdkSeat *seat = display ? gdk_display_get_default_seat(display) : NULL;
		if (seat) {
			g_signal_connect(seat, "notify", G_CALLBACK(appearance_gtk_display_state_changed), NULL);
			appearance_seat_hooked = TRUE;
		}
	}
}

static gboolean appearance_gtk_snapshot_refresh_cb(gpointer user_data)
{
	(void)user_data;
	if (!appearance_on_main_thread()) {
		/* a worker iterated the default context: leave the scheduled flag set and retry later with a
		 * timeout, not an always-ready idle that would spin */
		g_timeout_add(APPEARANCE_RETRY_TIMEOUT_MS, appearance_gtk_snapshot_refresh_cb, NULL);
		return G_SOURCE_REMOVE;
	}
	g_mutex_lock(&appearance_gtk_snapshot_lock);
	appearance_gtk_snapshot_scheduled = FALSE;
	g_mutex_unlock(&appearance_gtk_snapshot_lock);
	appearance_hook_gtk_state_on_main();
	appearance_refresh_gtk_snapshot_on_main();
	appearance_flush_snapshot_config_update_on_main();
	return G_SOURCE_REMOVE;
}

static void appearance_schedule_gtk_snapshot_refresh(void)
{
	g_mutex_lock(&appearance_gtk_snapshot_lock);
	gboolean schedule = !appearance_gtk_snapshot_scheduled;
	appearance_gtk_snapshot_scheduled = TRUE;
	g_mutex_unlock(&appearance_gtk_snapshot_lock);
	if (schedule)
		g_idle_add(appearance_gtk_snapshot_refresh_cb, NULL);
}

/* main.c: take the main-thread snapshot (and hook GTK settings/display changes) before app threads can use it */
void appearance_gtk_state_init(void)
{
	if (!appearance_on_main_thread()) {
		appearance_schedule_gtk_snapshot_refresh();
		return;
	}
	appearance_hook_gtk_state_on_main();
	appearance_refresh_gtk_snapshot_on_main();
}

/* Off the main thread this only reads the last main-thread snapshot (scheduling an update if none was taken yet),
 * never GTK/GDK; on the main thread it refreshes it first. An uninitialized snapshot returns safe nonzero
 * fallback geometry and asks the main thread to refresh and update the runtime configuration. */
static void appearance_get_gtk_snapshot(struct appearance_gtk_snapshot *snapshot)
{
	if (appearance_on_main_thread()) {
		appearance_gtk_state_init();
		g_mutex_lock(&appearance_gtk_snapshot_lock);
		*snapshot = appearance_gtk_snapshot;
		if (!snapshot->initialized)
			appearance_gtk_snapshot_fallback_used = TRUE;
		g_mutex_unlock(&appearance_gtk_snapshot_lock);
	} else {
		g_mutex_lock(&appearance_gtk_snapshot_lock);
		*snapshot = appearance_gtk_snapshot;
		if (!snapshot->initialized)
			appearance_gtk_snapshot_fallback_used = TRUE;
		g_mutex_unlock(&appearance_gtk_snapshot_lock);
	}
	if (!snapshot->initialized) {
		appearance_snapshot_apply_fallback(snapshot);
		appearance_schedule_gtk_snapshot_refresh();
	}
}

static int appearance_key_index(const char *key)
{
	if (!strcmp(key, "color-scheme"))
		return APPEARANCE_COLOR_SCHEME;
	if (!strcmp(key, "contrast"))
		return APPEARANCE_CONTRAST;
	if (!strcmp(key, "accent-color"))
		return APPEARANCE_ACCENT_COLOR;
	return -1;
}

struct appearance_state_snapshot {
	gboolean from_portal;
	guint32 color_scheme;
	guint32 contrast;
	guint32 accent_color;
	guint64 generation;
};

struct appearance_values {
	jint night;
	jfloat contrast;
	guint32 accent;
};

/* one locked snapshot of the portal/fallback state, so night mode, contrast and accent always come from
 * the same generation */
static struct appearance_state_snapshot appearance_get_state_snapshot(void)
{
	struct appearance_state_snapshot snapshot;
	g_mutex_lock(&appearance_state_lock);
	snapshot.from_portal = appearance_from_portal;
	snapshot.color_scheme = color_scheme;
	snapshot.contrast = contrast;
	snapshot.accent_color = accent_color;
	snapshot.generation = appearance_state_generation;
	g_mutex_unlock(&appearance_state_lock);
	return snapshot;
}

static gboolean appearance_gtk_dark_current(void)
{
	if (appearance_on_main_thread()) {
		gboolean dark = appearance_gtk_settings_dark();
		g_mutex_lock(&appearance_gtk_snapshot_lock);
		appearance_gtk_snapshot.dark = dark;
		g_mutex_unlock(&appearance_gtk_snapshot_lock);
		return dark;
	}
	struct appearance_gtk_snapshot snapshot;
	appearance_get_gtk_snapshot(&snapshot);
	return snapshot.dark;
}

/* consistent Java-visible values (night mode, contrast, accent) and the state generation they came from;
 * never call GTK while holding appearance_state_lock */
static void appearance_get_values(struct appearance_values *values, guint64 *generation_out)
{
	for (;;) {
		struct appearance_state_snapshot snapshot = appearance_get_state_snapshot();
		if (snapshot.from_portal) {
			values->night = snapshot.color_scheme == 1 ? /*UI_MODE_NIGHT_YES*/ 0x20 : /*UI_MODE_NIGHT_NO*/ 0x10;
			values->contrast = snapshot.contrast == 1 ? 1.0f : 0.0f;
			values->accent = snapshot.accent_color;
			if (generation_out)
				*generation_out = snapshot.generation;
			return;
		}
		gboolean dark = appearance_gtk_dark_current();
		struct appearance_state_snapshot check = appearance_get_state_snapshot();
		if (check.from_portal || check.generation != snapshot.generation)
			continue; /* the portal state arrived while GTK was read: take the portal snapshot */
		values->night = dark ? /*UI_MODE_NIGHT_YES*/ 0x20 : /*UI_MODE_NIGHT_NO*/ 0x10;
		values->contrast = 0.0f;
		values->accent = 0;
		if (generation_out)
			*generation_out = snapshot.generation;
		return;
	}
}

static GMutex appearance_gtk_color_scheme_lock;
static gboolean appearance_gtk_color_scheme_scheduled;
static guint32 appearance_gtk_color_scheme_pending;

/* main thread only */
static void appearance_apply_gtk_color_scheme_to_settings(guint32 scheme)
{
	GtkSettings *settings = gtk_settings_get_default();
	if (!settings)
		return;
#if GTK_CHECK_VERSION(4, 20, 0)
	/* 0 UNSUPPORTED, 1 DEFAULT, 2 DARK, 3 LIGHT (GtkInterfaceColorScheme) */
	g_object_set(settings, "gtk-interface-color-scheme",
	             scheme == 1 ? 2 : scheme == 2 ? 3 : 1, NULL);
#else
	g_object_set(settings, "gtk-application-prefer-dark-theme", scheme == 1, NULL);
#endif
}

static gboolean appearance_apply_gtk_color_scheme_on_main(gpointer user_data)
{
	(void)user_data;
	if (!appearance_on_main_thread()) {
		/* a worker iterated the default context: leave the scheduled flag set and retry later */
		g_timeout_add(APPEARANCE_RETRY_TIMEOUT_MS, appearance_apply_gtk_color_scheme_on_main, NULL);
		return G_SOURCE_REMOVE;
	}
	g_mutex_lock(&appearance_gtk_color_scheme_lock);
	appearance_gtk_color_scheme_scheduled = FALSE;
	guint32 scheme = appearance_gtk_color_scheme_pending;
	g_mutex_unlock(&appearance_gtk_color_scheme_lock);
	appearance_apply_gtk_color_scheme_to_settings(scheme);
	return G_SOURCE_REMOVE;
}

static void appearance_apply_gtk_color_scheme(guint32 scheme)
{
	/* GtkSettings is a GTK object: if Context's static init runs on a worker thread, apply the cached color
	 * scheme on the main thread instead */
	if (appearance_on_main_thread()) {
		g_mutex_lock(&appearance_gtk_color_scheme_lock);
		appearance_gtk_color_scheme_pending = scheme;
		g_mutex_unlock(&appearance_gtk_color_scheme_lock);
		appearance_apply_gtk_color_scheme_to_settings(scheme);
		return;
	}
	g_mutex_lock(&appearance_gtk_color_scheme_lock);
	appearance_gtk_color_scheme_pending = scheme;
	gboolean schedule = !appearance_gtk_color_scheme_scheduled;
	appearance_gtk_color_scheme_scheduled = TRUE;
	g_mutex_unlock(&appearance_gtk_color_scheme_lock);
	if (schedule)
		g_idle_add(appearance_apply_gtk_color_scheme_on_main, NULL);
}

static gboolean appearance_setting(const char *namespace, const char *key, GVariant *value)
{
	if (strcmp(namespace, "org.freedesktop.appearance"))
		return FALSE;
	gboolean scheme_changed = FALSE;
	guint32 scheme = 0;
	gboolean changed = FALSE;
	g_mutex_lock(&appearance_state_lock);
	gboolean was_from_portal = appearance_from_portal;
	if (!strcmp(key, "color-scheme") && g_variant_is_of_type(value, G_VARIANT_TYPE_UINT32)) {
		guint32 new_scheme = g_variant_get_uint32(value);
		changed = color_scheme != new_scheme;
		color_scheme = new_scheme;
		scheme = new_scheme;
		scheme_changed = TRUE;
	} else if (!strcmp(key, "contrast") && g_variant_is_of_type(value, G_VARIANT_TYPE_UINT32)) {
		guint32 new_contrast = g_variant_get_uint32(value);
		changed = contrast != new_contrast;
		contrast = new_contrast;
	} else if (!strcmp(key, "accent-color") && g_variant_is_of_type(value, G_VARIANT_TYPE("(ddd)"))) {
		double r, g, b;
		g_variant_get(value, "(ddd)", &r, &g, &b);
		guint32 new_accent = 0;
		if (r >= 0 && r <= 1 && g >= 0 && g <= 1 && b >= 0 && b <= 1)
			new_accent = 0xff000000 | (guint32)lround(r * 255) << 16 | (guint32)lround(g * 255) << 8 | (guint32)lround(b * 255);
		changed = accent_color != new_accent;
		accent_color = new_accent;
	} else {
		g_mutex_unlock(&appearance_state_lock);
		return FALSE;
	}
	appearance_from_portal = TRUE;
	if (changed || !was_from_portal)
		appearance_state_generation++;
	g_mutex_unlock(&appearance_state_lock);
	if (scheme_changed)
		appearance_apply_gtk_color_scheme(scheme);
	return TRUE;
}

static char *appearance_cache_dir(void)
{
	return g_build_filename(g_get_user_cache_dir(), APPEARANCE_CACHE_DIR, NULL);
}

static char *appearance_cache_path(void)
{
	return g_build_filename(g_get_user_cache_dir(), APPEARANCE_CACHE_DIR, APPEARANCE_CACHE_FILE, NULL);
}

/* a corrupt or missing cache is no appearance from the portal: GTK's fallback stays until the portal answers */
static gboolean appearance_load_cache(void)
{
	char *path = appearance_cache_path();
	GKeyFile *key_file = g_key_file_new();
	gboolean loaded = FALSE;
	gboolean apply_scheme = FALSE;
	guint32 loaded_scheme = 0;

	/* lock order: appearance_cache_lock -> appearance_state_lock (never the reverse) */
	g_mutex_lock(&appearance_cache_lock);
	loaded = g_key_file_load_from_file(key_file, path, G_KEY_FILE_NONE, NULL);
	g_free(path);
	if (loaded) {
		GError *error = NULL;
		guint64 cache_scheme = g_key_file_get_uint64(key_file, "appearance", "color-scheme", &error);
		gboolean have_scheme = !error && cache_scheme <= 2;
		g_clear_error(&error);
		guint64 cache_contrast = g_key_file_get_uint64(key_file, "appearance", "contrast", &error);
		gboolean have_contrast = !error && cache_contrast <= 1;
		g_clear_error(&error);
		guint64 cache_accent = g_key_file_get_uint64(key_file, "appearance", "accent-color", &error);
		gboolean have_accent = !error && cache_accent <= G_MAXUINT32
		                       && (cache_accent == 0 || (cache_accent & 0xff000000) == 0xff000000);
		g_clear_error(&error);
		loaded = have_scheme && have_contrast && have_accent;
		if (loaded) {
			g_mutex_lock(&appearance_state_lock);
			guint32 new_scheme = (guint32)cache_scheme;
			guint32 new_contrast = (guint32)cache_contrast;
			guint32 new_accent = (guint32)cache_accent;
			gboolean changed = !appearance_from_portal || color_scheme != new_scheme || contrast != new_contrast || accent_color != new_accent;
			color_scheme = new_scheme;
			contrast = new_contrast;
			accent_color = new_accent;
			appearance_from_portal = TRUE;
			if (changed)
				appearance_state_generation++;
			g_mutex_unlock(&appearance_state_lock);
			loaded_scheme = new_scheme;
			apply_scheme = TRUE;
		}
	}
	g_key_file_free(key_file);
	g_mutex_unlock(&appearance_cache_lock);
	if (apply_scheme)
		appearance_apply_gtk_color_scheme(loaded_scheme);
	return loaded;
}

/* g_file_set_contents() writes a temporary file in the same directory and renames it, so a reader never
 * sees a partial cache (and concurrent app processes leave a whole one). Taking the cache lock before the
 * state snapshot serializes snapshot+write, so an older snapshot can never overwrite a newer save. */
static void appearance_save_cache(void)
{
	g_mutex_lock(&appearance_cache_lock);
	/* lock order: appearance_cache_lock -> appearance_state_lock (never the reverse) */
	struct appearance_state_snapshot snapshot = appearance_get_state_snapshot();
	guint32 scheme = snapshot.color_scheme;
	guint32 contrast_value = snapshot.contrast;
	guint32 accent = snapshot.accent_color;
	GKeyFile *key_file = g_key_file_new();
	g_key_file_set_uint64(key_file, "appearance", "color-scheme", scheme);
	g_key_file_set_uint64(key_file, "appearance", "contrast", contrast_value);
	g_key_file_set_uint64(key_file, "appearance", "accent-color", accent);
	gsize length = 0;
	char *contents = g_key_file_to_data(key_file, &length, NULL);
	g_key_file_free(key_file);
	char *dir = appearance_cache_dir();
	char *path = appearance_cache_path();
	if (g_mkdir_with_parents(dir, 0700) == 0)
		g_file_set_contents(path, contents, (gssize)length, NULL);
	g_mutex_unlock(&appearance_cache_lock);
	g_free(path);
	g_free(dir);
	g_free(contents);
}

static void appearance_store_change_locked(gboolean colors, jint night, jfloat contrast_value, guint32 accent, guint64 generation)
{
	struct appearance_change *change = &appearance_pending_change;
	change->colors = change->colors || colors;
	if (!change->pending || generation >= change->generation) {
		change->pending = TRUE;
		change->night = night;
		change->contrast = contrast_value;
		change->accent = accent;
		change->generation = generation;
	}
}

/* main thread only: apply a coalesced change to Java/JNI and the GTK-backed caches */
static gboolean appearance_apply_change_on_main(const struct appearance_change *change)
{
	if (!appearance_on_main_thread())
		return FALSE;
	g_mutex_lock(&appearance_state_lock);
	gboolean superseded = change->generation < appearance_applied_generation;
	g_mutex_unlock(&appearance_state_lock);
	if (superseded)
		return TRUE;
	JNIEnv *env = get_jni_env();
	J__ActivityThread__setNightMode(env, change->night, change->contrast);
	if ((*env)->ExceptionCheck(env)) {
		(*env)->ExceptionDescribe(env);
		(*env)->ExceptionClear(env);
	}
	/* the dynamic colors depend on the contrast as well */
	if (change->colors) {
		g_mutex_lock(&appearance_state_lock);
		gboolean still_current = change->generation >= appearance_applied_generation;
		g_mutex_unlock(&appearance_state_lock);
		if (still_current) {
			J__ATLThemeOverlay__setAccentColor(env, change->accent);
			if ((*env)->ExceptionCheck(env)) {
				(*env)->ExceptionDescribe(env);
				(*env)->ExceptionClear(env);
			}
		}
	}
	g_mutex_lock(&appearance_state_lock);
	if (change->generation >= appearance_applied_generation) {
		appearance_applied_night = change->night;
		appearance_applied_contrast = change->contrast;
		appearance_applied_accent = change->accent;
		appearance_applied_generation = change->generation;
	}
	g_mutex_unlock(&appearance_state_lock);
	/* Gtk settings changes invalidate cached draws through WrapperWidget; the theme overlay changes Android
	 * resources without a GtkSettings notify, so invalidate the recorded draws here too */
	wrapper_widget_invalidate_all_draw_caches();
	activity_ensure_configuration();
	return TRUE;
}

static gboolean appearance_pending_change_idle(gpointer user_data);

/* main thread: take and apply the latest coalesced change */
static void appearance_flush_pending_change_on_main(void)
{
	if (!appearance_on_main_thread())
		return;
	struct appearance_change change;
	g_mutex_lock(&appearance_state_lock);
	if (!appearance_ready || !appearance_pending_change.pending) {
		g_mutex_unlock(&appearance_state_lock);
		return;
	}
	change = appearance_pending_change;
	memset(&appearance_pending_change, 0, sizeof(appearance_pending_change));
	g_mutex_unlock(&appearance_state_lock);
	if (appearance_apply_change_on_main(&change))
		return;
	/* the apply guard refused (not on main): put the change back instead of dropping it */
	gboolean schedule = FALSE;
	g_mutex_lock(&appearance_state_lock);
	appearance_store_change_locked(change.colors, change.night, change.contrast, change.accent, change.generation);
	if (!appearance_change_scheduled) {
		appearance_change_scheduled = TRUE;
		schedule = TRUE;
	}
	g_mutex_unlock(&appearance_state_lock);
	if (schedule)
		g_timeout_add(APPEARANCE_RETRY_TIMEOUT_MS, appearance_pending_change_idle, NULL);
}

static gboolean appearance_pending_change_idle(gpointer user_data)
{
	(void)user_data;
	if (!appearance_on_main_thread()) {
		/* a worker iterated the default context: leave the scheduled flag set and retry later */
		g_timeout_add(APPEARANCE_RETRY_TIMEOUT_MS, appearance_pending_change_idle, NULL);
		return G_SOURCE_REMOVE;
	}
	/* clear the scheduled flag before applying, so a change arriving during the JNI calls schedules
	 * another idle instead of being dropped */
	g_mutex_lock(&appearance_state_lock);
	appearance_change_scheduled = FALSE;
	g_mutex_unlock(&appearance_state_lock);
	appearance_flush_pending_change_on_main();
	return G_SOURCE_REMOVE;
}

/* the appearance changed while the app runs: a change of the global configuration, as on Android.
 * Off the main thread only the latest desired state is recorded and coalesced into one main-context idle;
 * Java/JNI and GTK work happens on the main thread. */
static void appearance_changed(gboolean colors)
{
	gboolean on_main = appearance_on_main_thread();
	gboolean schedule = FALSE;
	struct appearance_values values;
	guint64 generation;

	for (;;) {
		appearance_get_values(&values, &generation);
		g_mutex_lock(&appearance_state_lock);
		if (generation == appearance_state_generation)
			break;
		g_mutex_unlock(&appearance_state_lock);
	}
	if (!appearance_ready) {
		/* applied by appearance_app_ready() once the Application exists */
		appearance_pending = TRUE;
		g_mutex_unlock(&appearance_state_lock);
		return;
	}
	appearance_store_change_locked(colors, values.night, values.contrast, values.accent, generation);
	if (!on_main && !appearance_change_scheduled) {
		appearance_change_scheduled = TRUE;
		schedule = TRUE;
	}
	g_mutex_unlock(&appearance_state_lock);
	if (on_main)
		appearance_flush_pending_change_on_main();
	else if (schedule)
		g_idle_add(appearance_pending_change_idle, NULL);
}

/* main.c calls this once the Application is created (after onCreate()): asynchronous appearance changes can now
 * reach the Java configuration. A change that arrived during startup is applied here. */
void appearance_app_ready(void)
{
	gboolean on_main = appearance_on_main_thread();
	gboolean config_update = FALSE;
	g_mutex_lock(&appearance_state_lock);
	appearance_ready = TRUE;
	gboolean pending = appearance_pending;
	appearance_pending = FALSE;
	if (appearance_config_update_pending && on_main) {
		appearance_config_update_pending = FALSE;
		config_update = TRUE;
	}
	g_mutex_unlock(&appearance_state_lock);
	if (config_update)
		appearance_update_config_from_snapshot_on_main();
	struct appearance_values values;
	appearance_get_values(&values, NULL);
	g_mutex_lock(&appearance_state_lock);
	guint32 applied_night = appearance_applied_night;
	jfloat applied_contrast = appearance_applied_contrast;
	guint32 applied_accent = appearance_applied_accent;
	g_mutex_unlock(&appearance_state_lock);
	/* compare unconditionally, not only when reviewed pending changes: a missed notification (e.g. a
	 * cache load or portal reply that raced a startup read) is repaired here */
	gboolean colors = values.contrast != applied_contrast || values.accent != applied_accent;
	gboolean night_changed = values.night != applied_night;
	if (night_changed || colors || pending)
		appearance_changed(colors || pending);
}

/* the SettingChanged signal of org.freedesktop.portal.Settings: (ssv), on the main context */
static void appearance_signal_cb(GDBusConnection *connection, const gchar *sender_name, const gchar *object_path,
                                 const gchar *interface_name, const gchar *signal_name, GVariant *parameters,
                                 gpointer user_data)
{
	if (!g_variant_is_of_type(parameters, G_VARIANT_TYPE("(ssv)")))
		return;
	const char *namespace, *key;
	GVariant *value = NULL;
	g_variant_get(parameters, "(&s&sv)", &namespace, &key, &value);
	if (!value)
		return;
	struct appearance_values old_values;
	appearance_get_values(&old_values, NULL);
	if (appearance_setting(namespace, key, value)) {
		int index = appearance_key_index(key);
		if (index >= 0) {
			g_mutex_lock(&appearance_state_lock);
			appearance_key_seq[index]++;
			g_mutex_unlock(&appearance_state_lock);
		}
		struct appearance_values new_values;
		appearance_get_values(&new_values, NULL);
		gboolean night_changed = new_values.night != old_values.night;
		gboolean colors_changed = new_values.contrast != old_values.contrast || new_values.accent != old_values.accent;
		appearance_save_cache();
		if (night_changed || colors_changed)
			appearance_changed(colors_changed);
	}
	g_variant_unref(value);
}

struct appearance_read_request {
	guint64 key_seq[APPEARANCE_KEY_COUNT];
};

/* the reply of ReadAll(["org.freedesktop.appearance"]), (a{sa{sv}}): TRUE if it had a setting of the
 * appearance. Keys that a SettingChanged signal updated since the request are skipped: its reply is older. */
static gboolean appearance_read_all(GVariant *reply, const struct appearance_read_request *request)
{
	if (!g_variant_is_of_type(reply, G_VARIANT_TYPE("(a{sa{sv}})")) || g_variant_n_children(reply) < 1)
		return FALSE;
	GVariant *namespaces = g_variant_get_child_value(reply, 0);
	GVariant *settings = g_variant_lookup_value(namespaces, "org.freedesktop.appearance", G_VARIANT_TYPE_VARDICT);
	gboolean found = FALSE;
	if (settings) {
		GVariantIter iter;
		const char *key;
		GVariant *value;
		g_variant_iter_init(&iter, settings);
		while (g_variant_iter_next(&iter, "{&sv}", &key, &value)) {
			int index = appearance_key_index(key);
			gboolean stale = FALSE;
			if (request && index >= 0) {
				g_mutex_lock(&appearance_state_lock);
				stale = request->key_seq[index] != appearance_key_seq[index];
				g_mutex_unlock(&appearance_state_lock);
			}
			if (!stale)
				found |= appearance_setting("org.freedesktop.appearance", key, value);
			g_variant_unref(value);
		}
		g_variant_unref(settings);
	}
	g_variant_unref(namespaces);
	return found;
}

static void appearance_read_all_cb(GObject *bus, GAsyncResult *result, gpointer user_data)
{
	struct appearance_read_request *request = user_data;
	GError *error = NULL;
	GVariant *reply = g_dbus_connection_call_finish(G_DBUS_CONNECTION(bus), result, &error);
	if (reply) {
		struct appearance_values old_values;
		appearance_get_values(&old_values, NULL);
		if (appearance_read_all(reply, request)) {
			struct appearance_values new_values;
			appearance_get_values(&new_values, NULL);
			gboolean night_changed = new_values.night != old_values.night;
			gboolean colors_changed = new_values.contrast != old_values.contrast || new_values.accent != old_values.accent;
			appearance_save_cache();
			if (night_changed || colors_changed)
				appearance_changed(colors_changed);
		}
		g_variant_unref(reply);
	}
	g_clear_error(&error);
	g_free(request);
}

/* GDBus delivers a signal subscription and async call replies on the thread-default main context of the
 * thread that starts them, so start them with the global default context (the one GTK's main loop runs) as
 * thread-default. Pushing it when it already is the thread-default (or none is set) is unnecessary, and
 * g_main_context_push_thread_default() fails with a GLib critical if the current thread cannot acquire the
 * default context (another thread owns it while iterating it). Push only when needed and only after
 * acquiring it; push_thread_default() then acquires it recursively, so release our probe reference right
 * after the push and release the push's acquisition in the matching pop. */
static gboolean appearance_push_default_context(gboolean *pushed)
{
	*pushed = FALSE;
	if (g_main_context_get_thread_default() == NULL)
		return TRUE;
	GMainContext *context = g_main_context_default();
	if (!g_main_context_acquire(context))
		return FALSE;
	g_main_context_push_thread_default(context);
	g_main_context_release(context);
	*pushed = TRUE;
	return TRUE;
}

static void appearance_pop_default_context(gboolean pushed)
{
	if (pushed)
		g_main_context_pop_thread_default(g_main_context_default());
}

/* Main thread: subscribe to portal changes and read the appearance. This always borrows bus: the caller (or
 * the retry timeout's destroy notify) keeps a reference, and a stored or retried bus gets its own reference. */
static gboolean appearance_connect_bus_on_main(gpointer user_data)
{
	GDBusConnection *bus = user_data;
	if (!appearance_on_main_thread()) {
		/* a worker iterated the default context: let the main loop dispatch it later */
		g_timeout_add_full(G_PRIORITY_DEFAULT, APPEARANCE_RETRY_TIMEOUT_MS, appearance_connect_bus_on_main, g_object_ref(bus), g_object_unref);
		return G_SOURCE_REMOVE;
	}
	if (appearance_bus)
		return G_SOURCE_REMOVE;
	gboolean pushed = FALSE;
	if (!appearance_push_default_context(&pushed)) {
		/* the default context is owned by another thread right now: retry later */
		g_timeout_add_full(G_PRIORITY_DEFAULT, APPEARANCE_RETRY_TIMEOUT_MS, appearance_connect_bus_on_main, g_object_ref(bus), g_object_unref);
		return G_SOURCE_REMOVE;
	}
	appearance_bus = g_object_ref(bus);
	g_dbus_connection_signal_subscribe(bus, "org.freedesktop.portal.Desktop", "org.freedesktop.portal.Settings",
	                                   "SettingChanged", "/org/freedesktop/portal/desktop", "org.freedesktop.appearance",
	                                   G_DBUS_SIGNAL_FLAGS_NONE, appearance_signal_cb, NULL, NULL);
	struct appearance_read_request *request = g_new0(struct appearance_read_request, 1);
	g_mutex_lock(&appearance_state_lock);
	for (int i = 0; i < APPEARANCE_KEY_COUNT; i++)
		request->key_seq[i] = appearance_key_seq[i];
	g_mutex_unlock(&appearance_state_lock);
	GVariant *args = g_variant_ref_sink(g_variant_new("(^as)", (const char *const[]){"org.freedesktop.appearance", NULL}));
	g_dbus_connection_call(bus, "org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
	                       "org.freedesktop.portal.Settings", "ReadAll", args, G_VARIANT_TYPE("(a{sa{sv}})"),
	                       G_DBUS_CALL_FLAGS_NONE, -1, NULL, appearance_read_all_cb, request);
	g_variant_unref(args);
	appearance_pop_default_context(pushed);
	return G_SOURCE_REMOVE;
}

static void appearance_bus_ready(GObject *source, GAsyncResult *result, gpointer user_data)
{
	GError *error = NULL;
	GDBusConnection *bus = g_bus_get_finish(result, &error);
	if (!bus) {
		g_clear_error(&error);
		return;
	}
	/* a worker may have dispatched this on the default context; appearance_connect_bus_on_main() defers
	 * to the main thread in that case, taking its own reference for the retried timeout */
	appearance_connect_bus_on_main(bus);
	g_object_unref(bus);
}

/* Start the portal connection on the global default main context (NULL means the global default, not the
 * calling thread's thread-default context), so replies and signals reach the loop that GTK runs even when
 * Context's static initializer runs on a worker thread. The source is attached to that default context from
 * any thread and only dispatched by the main thread; retries use a timeout so a worker iterating the context
 * cannot spin on an always-ready idle. */
static gboolean appearance_start_portal(gpointer user_data)
{
	(void)user_data;
	if (!appearance_on_main_thread()) {
		g_timeout_add(APPEARANCE_RETRY_TIMEOUT_MS, appearance_start_portal, NULL);
		return G_SOURCE_REMOVE;
	}
	gboolean pushed = FALSE;
	if (!appearance_push_default_context(&pushed)) {
		g_timeout_add(APPEARANCE_RETRY_TIMEOUT_MS, appearance_start_portal, NULL);
		return G_SOURCE_REMOVE;
	}
	g_bus_get(G_BUS_TYPE_SESSION, NULL, appearance_bus_ready, NULL);
	appearance_pop_default_context(pushed);
	return G_SOURCE_REMOVE;
}

/* Apply the cached appearance at once and ask the portal asynchronously: the startup (and a portal that
 * does not answer) never waits for it, and the reply updates the app through the live-change path if the
 * desktop changed while the app was not running. The cache is loaded before the portal starts, even when
 * native_updateConfig() runs concurrently on two threads: a concurrent caller waits (bounded) on the cache
 * loading condition rather than reading fallback values and missing the load. */
static void appearance_init(void)
{
	gboolean load = FALSE;
	gboolean start = FALSE;
	g_mutex_lock(&appearance_state_lock);
	if (!appearance_cache_loaded) {
		if (!appearance_cache_loading) {
			appearance_cache_loading = TRUE;
			load = TRUE;
		} else {
			gint64 deadline = g_get_monotonic_time() + G_TIME_SPAN_SECOND;
			while (appearance_cache_loading && !appearance_cache_loaded) {
				if (!g_cond_wait_until(&appearance_state_cond, &appearance_state_lock, deadline))
					break;
			}
		}
	}
	if (!load && appearance_cache_loaded && !appearance_portal_started) {
		appearance_portal_started = TRUE;
		start = TRUE;
	}
	g_mutex_unlock(&appearance_state_lock);
	if (load) {
		gboolean loaded = appearance_load_cache();
		g_mutex_lock(&appearance_state_lock);
		appearance_cache_loading = FALSE;
		appearance_cache_loaded = TRUE;
		if (!appearance_portal_started) {
			appearance_portal_started = TRUE;
			start = TRUE;
		}
		gboolean notify = loaded && appearance_ready;
		if (loaded && !appearance_ready)
			appearance_pending = TRUE;
		g_cond_broadcast(&appearance_state_cond);
		g_mutex_unlock(&appearance_state_lock);
		if (notify)
			appearance_changed(TRUE);
	}
	if (start)
		g_idle_add(appearance_start_portal, NULL);
}

/* the window was resized: take the screen size of the configuration (and the window size that
 * DisplayMetrics reports) from its new size, like at the start from the window size option.
 * Main thread only: callers are Activity.internalWindowSizeChanged() on the main looper. */
JNIEXPORT void JNICALL Java_android_content_Context_native_1updateConfigFromWindow(JNIEnv *env, jclass this, jlong window_ptr, jobject config)
{
	if (!appearance_on_main_thread())
		return;
	GtkWidget *window = _PTR(window_ptr);
	if (!window)
		return;
	int width = 0, height = 0;
	if (!activity_window_android_size(GTK_WINDOW(window), &width, &height)) {
		width = gtk_widget_get_width(window);
		height = gtk_widget_get_height(window);
	}
	jclass display = (*env)->FindClass(env, "android/view/Display");
	(*env)->SetStaticIntField(env, display, _STATIC_FIELD_ID(display, "window_width", "I"), width);
	(*env)->SetStaticIntField(env, display, _STATIC_FIELD_ID(display, "window_height", "I"), height);
	GdkDisplay *gdk_display = gtk_widget_get_display(window);
	if (!gdk_display)
		return;
	GdkSurface *surface = gtk_native_get_surface(GTK_NATIVE(window));
	GdkMonitor *monitor = surface ? gdk_display_get_monitor_at_surface(gdk_display, surface) : NULL;
	if (!monitor)
		monitor = g_list_model_get_item(gdk_display_get_monitors(gdk_display), 0);
	else
		g_object_ref(monitor);
	if (monitor) {
		monitor_changed_cb(NULL, monitor, config);
		g_object_unref(monitor);
	}
}

/* updates the display size and configuration (e.g. after an activity's orientation letterbox was applied).
 * Main thread only (GTK window/display). */
void update_display_config_for_window(GtkWindow *window)
{
	if (!window)
		return;
	int width = 0, height = 0;
	if (!activity_window_android_size(window, &width, &height)) {
		width = gtk_widget_get_width(GTK_WIDGET(window));
		height = gtk_widget_get_height(GTK_WIDGET(window));
	}
	if (width <= 0 || height <= 0)
		return;
	JNIEnv *env = get_jni_env();
	jclass display = (*env)->FindClass(env, "android/view/Display");
	(*env)->SetStaticIntField(env, display, _STATIC_FIELD_ID(display, "window_width", "I"), width);
	(*env)->SetStaticIntField(env, display, _STATIC_FIELD_ID(display, "window_height", "I"), height);
	(*env)->DeleteLocalRef(env, display);
	GdkSurface *surface = gtk_native_get_surface(GTK_NATIVE(window));
	GdkDisplay *gdk_display = gtk_widget_get_display(GTK_WIDGET(window));
	GdkMonitor *monitor = surface ? gdk_display_get_monitor_at_surface(gdk_display, surface) : NULL;
	if (!monitor)
		monitor = g_list_model_get_item(gdk_display_get_monitors(gdk_display), 0);
	else
		g_object_ref(monitor);
	if (!monitor)
		return;
	monitor_changed_cb(NULL, monitor, NULL);
	g_object_unref(monitor);
}

/* the highest scale of the monitors, since the window can be moved to any of them */
JNIEXPORT jdouble JNICALL Java_android_content_Context_native_1getMonitorScale(JNIEnv *env, jclass this)
{
	struct appearance_gtk_snapshot snapshot;
	appearance_get_gtk_snapshot(&snapshot);
	return snapshot.max_scale;
}

JNIEXPORT void JNICALL Java_android_content_Context_native_1updateConfig(JNIEnv *env, jclass this, jobject config)
{
	struct appearance_gtk_snapshot snapshot;
	appearance_get_gtk_snapshot(&snapshot);
	apply_monitor_size_to_config(snapshot.monitor_width, snapshot.monitor_height, config);

	/* DisplayContent.computeScreenConfiguration() and PhoneWindowManager.adjustConfigurationLw(): a keyboard
	 * makes the configuration QWERTY with the hard keyboard not hidden, without one it is NOKEYS with the hard
	 * keyboard hidden (the soft input stays, ATL shows GTK's). Navigation is DPAD only for a device with
	 * DPAD_CENTER as well (EventHub's DPAD_REQUIRED_KEYCODES), which a PC keyboard has not (KEY_SELECT in
	 * Generic.kl): NONAV, so navigation is hidden. */
	gboolean keyboard = snapshot.keyboard;
	_SET_INT_FIELD(config, "keyboard", keyboard ? /*KEYBOARD_QWERTY*/ 2 : /*KEYBOARD_NOKEYS*/ 1);
	_SET_INT_FIELD(config, "keyboardHidden", /*KEYBOARDHIDDEN_NO*/ 1);
	_SET_INT_FIELD(config, "hardKeyboardHidden", keyboard ? /*HARDKEYBOARDHIDDEN_NO*/ 1 : /*HARDKEYBOARDHIDDEN_YES*/ 2);
	_SET_INT_FIELD(config, "navigation", /*NAVIGATION_NONAV*/ 1);
	_SET_INT_FIELD(config, "navigationHidden", /*NAVIGATIONHIDDEN_YES*/ 2);

	appearance_init();
	/* read one consistent snapshot: night mode, contrast and accent must not mix generations. A portal
	 * state that changes while this worker applies the values is repaired below and recorded only if its
	 * generation is still current, so an older worker config never overwrites newer applied state. */
	struct appearance_values values;
	guint64 generation;
	appearance_get_values(&values, &generation);
	_SET_INT_FIELD(config, "uiMode", (_GET_INT_FIELD(config, "uiMode") & ~/*UI_MODE_NIGHT_MASK*/ 0x30) | values.night);
	jclass ui_mode_manager = (*env)->FindClass(env, "android/app/UiModeManager");
	(*env)->SetStaticFloatField(env, ui_mode_manager, _STATIC_FIELD_ID(ui_mode_manager, "sContrast", "F"), values.contrast);
	jclass theme_overlay = (*env)->FindClass(env, "android/atl/ATLThemeOverlay");
	_SET_STATIC_INT_FIELD(theme_overlay, "sAccentColor", values.accent);
	g_mutex_lock(&appearance_state_lock);
	gboolean stale = generation != appearance_state_generation || generation < appearance_applied_generation;
	if (!stale) {
		appearance_applied_night = values.night;
		appearance_applied_contrast = values.contrast;
		appearance_applied_accent = values.accent;
		appearance_applied_generation = generation;
	}
	g_mutex_unlock(&appearance_state_lock);
	if (stale)
		appearance_changed(TRUE);
}

/* Main thread only (GTK window/display). */
void update_config_for_window(GtkWindow *window)
{
	GdkSurface *surface = gtk_native_get_surface(GTK_NATIVE(window));
	monitor_changed_cb(surface, gdk_display_get_monitor_at_surface(gdk_display_get_default(), surface), NULL);
	g_signal_connect(surface, "enter-monitor", G_CALLBACK(monitor_changed_cb), NULL);
	display_track_rotation(window);
}

JNIEXPORT void JNICALL Java_android_content_Context_nativeOpenFile(JNIEnv *env, jclass class, jint fd)
{
	GDBusConnection *connection = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
	OpenURI *openuri = open_uri_proxy_new_sync(connection, 0, "org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop", NULL, NULL);
	GVariantBuilder opt_builder;
	g_variant_builder_init(&opt_builder, G_VARIANT_TYPE_VARDICT);
	GUnixFDList *fd_list = g_unix_fd_list_new_from_array(&fd, 1);
	open_uri_call_open_file_sync(openuri, "", g_variant_new("h", 0), g_variant_builder_end(&opt_builder), fd_list, NULL, NULL, NULL, NULL);
	g_object_unref(fd_list);
	g_object_unref(openuri);
	g_object_unref(connection);
}

/* the desktop's choice of applications for a shared file (fd) or link: OpenURI with «ask» (the dialog of the
 * desktop's portal); FALSE if the portal does not take the call */
static gboolean open_with(int fd, const char *uri)
{
	GDBusConnection *connection = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
	if (!connection)
		return FALSE;
	GError *error = NULL;
	OpenURI *openuri = open_uri_proxy_new_sync(connection, 0, "org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop", NULL, &error);
	gboolean ok = FALSE;
	if (openuri) {
		GVariantBuilder opt_builder;
		g_variant_builder_init(&opt_builder, G_VARIANT_TYPE_VARDICT);
		g_variant_builder_add(&opt_builder, "{sv}", "ask", g_variant_new_boolean(TRUE));
		if (fd >= 0) {
			GUnixFDList *fd_list = g_unix_fd_list_new_from_array((int[]){dup(fd)}, 1);
			ok = open_uri_call_open_file_sync(openuri, "", g_variant_new("h", 0), g_variant_builder_end(&opt_builder), fd_list, NULL, NULL, NULL, &error);
			g_object_unref(fd_list);
		} else if (uri) {
			ok = open_uri_call_open_uri_sync(openuri, "", uri, g_variant_builder_end(&opt_builder), NULL, NULL, &error);
		} else {
			g_variant_builder_clear(&opt_builder);
		}
		g_object_unref(openuri);
	}
	if (!ok && error)
		fprintf(stderr, "open_with: %s\n", error->message);
	g_clear_error(&error);
	g_object_unref(connection);
	return ok;
}

JNIEXPORT jboolean JNICALL Java_android_content_Context_nativeOpenWith(JNIEnv *env, jclass class, jint fd, jstring uri_jstr)
{
	const char *uri = uri_jstr ? (*env)->GetStringUTFChars(env, uri_jstr, NULL) : NULL;
	gboolean ok = open_with(fd, uri);
	if (uri)
		(*env)->ReleaseStringUTFChars(env, uri_jstr, uri);
	return ok;
}

char *fd_get_path(int fd)
{
	char *fdlink = g_strdup_printf("/proc/self/fd/%d", fd);
	char *buf = g_malloc(PATH_MAX);

	ssize_t len = readlink(fdlink, buf, PATH_MAX - 1);
	g_free(fdlink);
	if (len < 0)
		return NULL;

	buf[len] = '\0';
	return buf;
}

extern GtkWindow *window;

static void share_save_callback(GObject *dialog, GAsyncResult *result, gpointer user_data)
{
	int fd = GPOINTER_TO_INT(user_data);
	GFile *file = gtk_file_dialog_save_finish(GTK_FILE_DIALOG(dialog), result, NULL);
	if (file) {
		GError *error = NULL;
		lseek(fd, 0, SEEK_SET);
		GInputStream *in = g_unix_input_stream_new(fd, TRUE);
		GFileOutputStream *out = g_file_replace(file, NULL, FALSE, G_FILE_CREATE_NONE, NULL, &error);
		if (out) {
			g_output_stream_splice(G_OUTPUT_STREAM(out), in, G_OUTPUT_STREAM_SPLICE_CLOSE_TARGET, NULL, &error);
			g_object_unref(out);
		}
		if (error) {
			fprintf(stderr, "share: saving the file failed: %s\n", error->message);
			g_error_free(error);
		}
		g_object_unref(in);
		g_object_unref(file);
	} else {
		close(fd);
	}
	g_object_unref(dialog);
}

enum {
	SHARE_CANCEL,
	SHARE_COPY,
	SHARE_EMAIL,
	SHARE_SAVE,
	SHARE_OPEN_WITH,
	SHARE_APP_BASE = 100, /* SHARE_APP_BASE + i: the i-th installed app (Context.runShareAppTarget()) */
};

/* runs the share target the user picked in the share sheet, after it was closed */
static void share_sheet_destroyed(GtkWindow *sheet, gpointer text_jstr)
{
	JNIEnv *env = get_jni_env();
	int button_id = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(sheet), "target"));
	const char *text = NULL;
	if (text_jstr)
		text = (*env)->GetStringUTFChars(env, text_jstr, NULL);
	int fd = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(sheet), "fd"));
	printf("share_sheet_destroyed: button_id=%d, text=%s, fd=%d\n", button_id, text, fd);
	if (button_id == SHARE_COPY) {
		printf("Copy\n");
		GdkClipboard *clipboard = gdk_display_get_clipboard(gtk_root_get_display(GTK_ROOT(window)));
		if (fd) {
			char *path = fd_get_path(fd);
			GFile *file = g_file_new_for_path(path);
			gdk_clipboard_set(clipboard, G_TYPE_FILE, file);
			g_object_unref(file);
			g_free(path);
		}
		if (text) {
			gdk_clipboard_set_text(clipboard, text);
		}
	} else if (button_id == SHARE_EMAIL) {
		printf("Email\n");
		GDBusConnection *connection = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
		Email *email = email_proxy_new_sync(connection, 0, "org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop", NULL, NULL);
		GUnixFDList *fd_list = g_unix_fd_list_new();
		GVariantBuilder opt_builder;
		g_variant_builder_init(&opt_builder, G_VARIANT_TYPE_VARDICT);
		if (text_jstr) {
			const char *text = (*env)->GetStringUTFChars(env, text_jstr, NULL);
			g_variant_builder_add(&opt_builder, "{sv}", "body", g_variant_new_string(text));
			(*env)->ReleaseStringUTFChars(env, text_jstr, text);
		}
		if (fd) {
			int fd_handle = g_unix_fd_list_append(fd_list, fd, NULL);
			GVariantBuilder fd_array_builder;
			g_variant_builder_init(&fd_array_builder, G_VARIANT_TYPE("ah"));
			g_variant_builder_add(&fd_array_builder, "h", fd_handle);
			g_variant_builder_add(&opt_builder, "{sv}", "attachment_fds", g_variant_builder_end(&fd_array_builder));
			/* The `attachment_fds` option is ignored by most email applications, so we also set the file path as subject */
			char *path = fd_get_path(fd);
			g_variant_builder_add(&opt_builder, "{sv}", "subject", g_variant_new_string(path));
			g_free(path);
		}
		email_call_compose_email_sync(email, "", g_variant_builder_end(&opt_builder), fd_list, NULL, NULL, NULL, NULL);
		g_object_unref(fd_list);
		g_object_unref(email);
		g_object_unref(connection);
	} else if (button_id == SHARE_OPEN_WITH) {
		open_with(fd, NULL);
	} else if (button_id >= SHARE_APP_BASE) {
		J__Context__runShareAppTarget(env, button_id - SHARE_APP_BASE);
		if ((*env)->ExceptionCheck(env)) {
			(*env)->ExceptionDescribe(env);
			(*env)->ExceptionClear(env);
		}
	} else if (button_id == SHARE_SAVE) {
		GtkFileDialog *save_dialog = gtk_file_dialog_new();
		gtk_file_dialog_set_title(save_dialog, atl_gtk_text("Save a File"));
		gtk_file_dialog_set_accept_label(save_dialog, atl_gtk_text("_Save"));
		char *path = fd_get_path(fd);
		if (path) {
			char *name = g_path_get_basename(path);
			gtk_file_dialog_set_initial_name(save_dialog, name);
			g_free(name);
			g_free(path);
		}
		gtk_file_dialog_save(save_dialog, window, NULL, share_save_callback, GINT_TO_POINTER(dup(fd)));
	}
	if (text_jstr) {
		(*env)->ReleaseStringUTFChars(env, text_jstr, text);
		_UNREF(text_jstr);
	}
	if (fd)
		close(fd);
}

static void share_target_clicked(GtkButton *button, GtkWindow *sheet)
{
	g_object_set_data(G_OBJECT(sheet), "target", g_object_get_data(G_OBJECT(button), "target"));
	gtk_window_close(sheet);
}

static void share_sheet_add_target(GtkWidget *targets, GtkWindow *sheet, int target, GIcon *icon, const char *label)
{
	GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
	GtkWidget *image = gtk_image_new_from_gicon(icon);
	gtk_image_set_pixel_size(GTK_IMAGE(image), 40);
	gtk_box_append(GTK_BOX(box), image);
	GtkWidget *text = gtk_label_new(label);
	gtk_label_set_wrap(GTK_LABEL(text), TRUE);
	gtk_label_set_justify(GTK_LABEL(text), GTK_JUSTIFY_CENTER);
	gtk_label_set_max_width_chars(GTK_LABEL(text), 12);
	gtk_box_append(GTK_BOX(box), text);
	GtkWidget *button = gtk_button_new();
	gtk_button_set_child(GTK_BUTTON(button), box);
	gtk_widget_add_css_class(button, "flat");
	gtk_widget_set_size_request(button, 96, -1);
	g_object_set_data(G_OBJECT(button), "target", GINT_TO_POINTER(target));
	g_signal_connect(button, "clicked", G_CALLBACK(share_target_clicked), sheet);
	if (GTK_IS_FLOW_BOX(targets))
		gtk_flow_box_append(GTK_FLOW_BOX(targets), button);
	else
		gtk_box_append(GTK_BOX(targets), button);
}

static const char *jstring_or(JNIEnv *env, jobjectArray labels, int index, const char *fallback, char **to_free)
{
	jstring label = labels ? (*env)->GetObjectArrayElement(env, labels, index) : NULL;
	if (!label)
		return fallback;
	const char *utf = (*env)->GetStringUTFChars(env, label, NULL);
	*to_free = g_strdup(utf);
	(*env)->ReleaseStringUTFChars(env, label, utf);
	return *to_free;
}

/* The XDG specification does not provide anything comparable to the Android share API yet. Therefore, we provide
 * a share sheet like Android's chooser allowing the user to copy to clipboard, send per mail using the
 * composeEmail portal, or save a shared file. The labels (title, copy, save) come from the framework
 * resources, so they are in the app's language; the mail target carries the name of the mail application.
 */
JNIEXPORT void JNICALL Java_android_content_Context_nativeShareFile(JNIEnv *env, jclass class, jstring text_jstr, jint fd, jobjectArray labels,
                                                                  jobjectArray app_labels, jobjectArray app_icons)
{
	char *title_free = NULL, *copy_free = NULL, *save_free = NULL, *open_with_free = NULL;
	const char *title = jstring_or(env, labels, 0, "Share", &title_free);
	const char *copy = jstring_or(env, labels, 1, "Copy", &copy_free);
	const char *save = jstring_or(env, labels, 2, "Save", &save_free);
	const char *open_with_label = labels && (*env)->GetArrayLength(env, labels) > 3 ?
	    jstring_or(env, labels, 3, "Open with", &open_with_free) : "Open with";

	GtkWidget *sheet = gtk_window_new();
	gtk_window_set_title(GTK_WINDOW(sheet), title);
	gtk_window_set_transient_for(GTK_WINDOW(sheet), window);
	gtk_window_set_modal(GTK_WINDOW(sheet), TRUE);
	gtk_window_set_resizable(GTK_WINDOW(sheet), FALSE);
	GtkWidget *content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
	gtk_widget_set_margin_start(content, 24);
	gtk_widget_set_margin_end(content, 24);
	gtk_widget_set_margin_bottom(content, 20);

	/* the heading is the title bar: the sheet is a card with rounded corners and a shadow, like
	 * Android's chooser, and can be moved by it */
	GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
	gtk_widget_set_margin_start(header, 24);
	gtk_widget_set_margin_end(header, 12);
	gtk_widget_set_margin_top(header, 12);
	gtk_widget_set_margin_bottom(header, 4);
	GtkWidget *heading = gtk_label_new(title);
	gtk_widget_add_css_class(heading, "title-3");
	gtk_label_set_xalign(GTK_LABEL(heading), 0);
	gtk_widget_set_hexpand(heading, TRUE);
	gtk_box_append(GTK_BOX(header), heading);
	GtkWidget *close = gtk_button_new_from_icon_name("window-close-symbolic");
	gtk_widget_add_css_class(close, "flat");
	gtk_widget_add_css_class(close, "circular");
	gtk_widget_set_valign(close, GTK_ALIGN_CENTER);
	g_signal_connect_swapped(close, "clicked", G_CALLBACK(gtk_window_close), sheet);
	gtk_box_append(GTK_BOX(header), close);
	gtk_window_set_titlebar(GTK_WINDOW(sheet), header);

	/* what is shared, like the preview at the top of Android's chooser */
	char *preview = NULL;
	if (fd != -1) {
		char *path = fd_get_path(fd);
		preview = path ? g_path_get_basename(path) : NULL;
		g_free(path);
		g_object_set_data(G_OBJECT(sheet), "fd", GINT_TO_POINTER(dup(fd)));
	} else if (text_jstr) {
		const char *text = (*env)->GetStringUTFChars(env, text_jstr, NULL);
		preview = g_strdup(text);
		(*env)->ReleaseStringUTFChars(env, text_jstr, text);
	}
	if (preview) {
		GtkWidget *label = gtk_label_new(preview);
		gtk_label_set_wrap(GTK_LABEL(label), TRUE);
		gtk_label_set_lines(GTK_LABEL(label), 3);
		gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_END);
		gtk_label_set_max_width_chars(GTK_LABEL(label), 48);
		gtk_label_set_width_chars(GTK_LABEL(label), 36);
		gtk_label_set_xalign(GTK_LABEL(label), 0);
		gtk_widget_set_margin_start(label, 12);
		gtk_widget_set_margin_end(label, 12);
		gtk_widget_set_margin_top(label, 10);
		gtk_widget_set_margin_bottom(label, 10);
		GtkWidget *card = gtk_frame_new(NULL);
		gtk_widget_add_css_class(card, "view");
		gtk_frame_set_child(GTK_FRAME(card), label);
		gtk_box_append(GTK_BOX(content), card);
		g_free(preview);
	}

	GtkWidget *targets = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
	GIcon *icon;
	/* the other installed apps that take it, first, as Android's chooser lists apps before its own actions */
	int apps = app_labels ? (*env)->GetArrayLength(env, app_labels) : 0;
	GtkWidget *app_targets = NULL;
	if (apps > 0) {
		app_targets = gtk_flow_box_new();
		gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(app_targets), GTK_SELECTION_NONE);
		gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(app_targets), 5);
		gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(app_targets), TRUE);
	}
	for (int i = 0; i < apps; i++) {
		char *label_free = NULL, *icon_free = NULL;
		const char *label = jstring_or(env, app_labels, i, "?", &label_free);
		const char *icon_path = jstring_or(env, app_icons, i, NULL, &icon_free);
		if (icon_path) {
			GFile *file = g_file_new_for_path(icon_path);
			icon = g_file_icon_new(file);
			g_object_unref(file);
		} else {
			icon = g_themed_icon_new("application-x-executable");
		}
		share_sheet_add_target(app_targets, GTK_WINDOW(sheet), SHARE_APP_BASE + i, icon, label);
		g_object_unref(icon);
		g_free(label_free);
		g_free(icon_free);
	}
	if (app_targets)
		gtk_box_append(GTK_BOX(content), app_targets);
	if (fd != -1) {                 /* the desktop's choice of applications for the file (OpenURI portal) */
		icon = g_themed_icon_new("document-open");
		share_sheet_add_target(targets, GTK_WINDOW(sheet), SHARE_OPEN_WITH, icon, open_with_label);
		g_object_unref(icon);
	}
	icon = g_themed_icon_new("edit-copy");
	share_sheet_add_target(targets, GTK_WINDOW(sheet), SHARE_COPY, icon, copy);
	g_object_unref(icon);
	GAppInfo *mail = g_app_info_get_default_for_uri_scheme("mailto");
	if (mail) {
		icon = g_app_info_get_icon(mail);
		icon = icon ? g_object_ref(icon) : g_themed_icon_new("mail-send");
		share_sheet_add_target(targets, GTK_WINDOW(sheet), SHARE_EMAIL, icon, g_app_info_get_display_name(mail));
		g_object_unref(icon);
		g_object_unref(mail);
	} else if (g_file_test("/.flatpak-info", G_FILE_TEST_EXISTS)) {
		/* in a Flatpak the host's applications are not visible, but the Email portal reaches the mail program */
		char *mail_free = NULL;
		const char *mail_label = labels && (*env)->GetArrayLength(env, labels) > 4 ? jstring_or(env, labels, 4, "Email", &mail_free) : "Email";
		icon = g_themed_icon_new("mail-send");
		share_sheet_add_target(targets, GTK_WINDOW(sheet), SHARE_EMAIL, icon, mail_label);
		g_object_unref(icon);
		g_free(mail_free);
	}
	if (fd != -1) {
		icon = g_themed_icon_new("document-save");
		share_sheet_add_target(targets, GTK_WINDOW(sheet), SHARE_SAVE, icon, save);
		g_object_unref(icon);
	}
	gtk_box_append(GTK_BOX(content), targets);
	gtk_window_set_child(GTK_WINDOW(sheet), content);

	GtkEventController *shortcuts = gtk_shortcut_controller_new();
	gtk_shortcut_controller_add_shortcut(GTK_SHORTCUT_CONTROLLER(shortcuts),
	                                     gtk_shortcut_new(gtk_keyval_trigger_new(GDK_KEY_Escape, 0), gtk_named_action_new("window.close")));
	gtk_widget_add_controller(sheet, shortcuts);

	g_signal_connect(sheet, "destroy", G_CALLBACK(share_sheet_destroyed), _REF(text_jstr));
	gtk_window_present(GTK_WINDOW(sheet));
	g_free(title_free);
	g_free(copy_free);
	g_free(save_free);
	g_free(open_with_free);
}

static void on_bus_acquired(GDBusConnection *connection, const char *name, gpointer user_data)
{
	Connector1 *connector1 = user_data;
	g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(connector1),
	                                 connection, "/org/unifiedpush/Connector", NULL);
}

static gboolean on_new_endpoint(Connector1 *connector, GDBusMethodInvocation *invocation, gpointer user_data)
{
	GVariant *parameters = g_dbus_method_invocation_get_parameters(invocation);
	const char *token;
	g_variant_get_child(parameters, 0, "s", &token);
	const char *endpoint;
	g_variant_get_child(parameters, 1, "s", &endpoint);
	connector1_complete_new_endpoint(connector, invocation);

	JNIEnv *env = get_jni_env();
	jobject intent = J_new__Intent(env);
	_SET_OBJ_FIELD(intent, "action", "Ljava/lang/String;", _JSTRING("org.unifiedpush.android.connector.NEW_ENDPOINT"));
	J__Intent__putExtraCharSequence(env, intent, _JSTRING("token"), _JSTRING(token));
	J__Intent__putExtraCharSequence(env, intent, _JSTRING("endpoint"), _JSTRING(endpoint));

	jobject context = _GET_STATIC_OBJ_FIELD(_CACHED_CLASS(Context), "this_application", "Landroid/app/Application;");
	J__Context__sendBroadcast(env, context, intent);
	if ((*env)->ExceptionCheck(env)) {
		(*env)->ExceptionDescribe(env);
		(*env)->ExceptionClear(env);
	}
	return TRUE;
}

static gboolean on_message(Connector1 *connector, GDBusMethodInvocation *invocation, gpointer user_data)
{
	GVariant *parameters = g_dbus_method_invocation_get_parameters(invocation);
	const char *token;
	g_variant_get_child(parameters, 0, "s", &token);
	gsize size;
	const int8_t *message = g_variant_get_fixed_array(g_variant_get_child_value(parameters, 1), &size, 1);
	connector1_complete_message(connector, invocation);

	JNIEnv *env = get_jni_env();
	jobject intent = J_new__Intent(env);
	_SET_OBJ_FIELD(intent, "action", "Ljava/lang/String;", _JSTRING("org.unifiedpush.android.connector.MESSAGE"));
	J__Intent__putExtraCharSequence(env, intent, _JSTRING("token"), _JSTRING(token));
	jbyteArray bytesMessage = (*env)->NewByteArray(env, size);
	(*env)->SetByteArrayRegion(env, bytesMessage, 0, size, message);
	J__Intent__putExtraByteArray(env, intent, _JSTRING("bytesMessage"), bytesMessage);

	jobject context = _GET_STATIC_OBJ_FIELD(_CACHED_CLASS(Context), "this_application", "Landroid/app/Application;");
	J__Context__sendBroadcast(env, context, intent);
	if ((*env)->ExceptionCheck(env)) {
		(*env)->ExceptionDescribe(env);
		(*env)->ExceptionClear(env);
	}
	return TRUE;
}

JNIEXPORT void JNICALL Java_android_content_Context_nativeExportUnifiedPush(JNIEnv *env, jclass this, jstring application_jstr)
{
	const char *application = (*env)->GetStringUTFChars(env, application_jstr, NULL);

	Connector1 *connector1 = connector1_skeleton_new();
	g_signal_connect(connector1, "handle-new-endpoint", G_CALLBACK(on_new_endpoint), NULL);
	g_signal_connect(connector1, "handle-message", G_CALLBACK(on_message), NULL);
	g_bus_own_name(G_BUS_TYPE_SESSION, application, G_BUS_NAME_OWNER_FLAGS_NONE,
	               on_bus_acquired, NULL, NULL, connector1, NULL);
	(*env)->ReleaseStringUTFChars(env, application_jstr, application);
}

JNIEXPORT void JNICALL Java_android_content_Context_nativeRegisterUnifiedPush(JNIEnv *env, jclass this, jstring token_jstr, jstring application_jstr)
{
	const char *token = (*env)->GetStringUTFChars(env, token_jstr, NULL);
	const char *application = (*env)->GetStringUTFChars(env, application_jstr, NULL);

	GDBusConnection *connection = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
	Distributor1 *distributor1 = distributor1_proxy_new_sync(connection, 0, "org.unifiedpush.Distributor.kde", "/org/unifiedpush/Distributor", NULL, NULL);
	GError *error = NULL;
	distributor1_call_register(distributor1, application, token, "", NULL, NULL, &error);
	if (error) {
		printf("nativeRegisterUnifiedPush: error=%s\n", error->message);
		g_error_free(error);
	}
	g_object_unref(distributor1);
	g_object_unref(connection);

	(*env)->ReleaseStringUTFChars(env, token_jstr, token);
	(*env)->ReleaseStringUTFChars(env, application_jstr, application);
}

JNIEXPORT void JNICALL Java_android_content_Context_nativeStartExternalService(JNIEnv *env, jclass this, jobject intent)
{
	GVariant *variant = intent_serialize(env, intent);
	jstring package_jstr = _GET_OBJ_FIELD(intent, "packageName", "Ljava/lang/String;");
	const char *package = (*env)->GetStringUTFChars(env, package_jstr, NULL);
	char *object_path = g_strdup_printf("/%s", package);
	g_strdelimit(object_path, ".", '/');
	GDBusConnection *connection = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
	GActionGroup *action_group = G_ACTION_GROUP(g_dbus_action_group_get(connection, package, object_path));
	g_action_group_activate_action(action_group, "startService", variant);
	g_object_unref(action_group);
	g_object_unref(connection);
	g_free(object_path);
	(*env)->ReleaseStringUTFChars(env, package_jstr, package);
}
