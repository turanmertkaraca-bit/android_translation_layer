#ifndef WRAPPER_WIDGET_H
#define WRAPPER_WIDGET_H

#include <gtk/gtk.h>
#include <jni.h>

G_DECLARE_FINAL_TYPE(WrapperWidget, wrapper_widget, WRAPPER, WIDGET, GtkWidget)

struct _WrapperWidget {
	GtkWidget parent_instance;
	GtkWidget *child;
	GtkWidget *background;
	JavaVM *jvm;
	jobject jobj;
	jobject canvas;
	int layout_width;
	int layout_height;
	int real_width;
	int real_height;
	gboolean laid_out; /* real_width/real_height come from View.layout(), 0 included */
	gboolean needs_allocation;
	/* GTK has called size_allocate() for this wrapper at least once (it may be 0x0 when Android draws it;
	 * before that gtk_widget_snapshot_child() warns about a missing allocation) */
	gboolean gtk_allocated;
	/* the Android view is GONE: hide synchronously in snapshot even while the GTK visibility update waits for
	 * the idle (a GONE child is not laid out and would otherwise be snapshotted without an allocation) */
	gboolean gone;
	gboolean intercepting_touch;
	gboolean custom_dispatch_touch;
	/* the DecorView, where the Java dispatch of the pointer events starts (like ViewRootImpl's root view) */
	gboolean touch_root;
	gboolean hover_exit_pending;
	gboolean hover_enter_pending;
	gboolean has_focus;
	gboolean animating; /* a view animation (android.view.animation) is set on the view */
	guint animation_tick; /* redraws the view in every frame while the animation runs */
	int hover_x;
	int hover_y;
	bool have_custom_draw_method;
	bool have_custom_computeScroll;
	/* elevation shadow around the view's outline, drawn when shadow_z > 0 */
	graphene_rect_t shadow_rect;
	float shadow_radius;
	float shadow_z;
	float shadow_alpha;
	/* the light source (hwui's LightingInfo, from the theme's Lighting attributes) */
	float light_y;
	float light_z;
	float light_radius;
	float ambient_shadow_alpha;
	float spot_shadow_alpha;
	/* clipping like AOSP: clipChildren of the view (as a parent, default on) clips each child to
	 * its bounds; setClipBounds() and setClipToOutline() clip the view itself */
	gboolean clip_children;
	gboolean has_clip_bounds;
	graphene_rect_t clip_bounds;
	gboolean has_outline_clip;
	GskRoundedRect outline_clip; /* used when outline_clip_path is NULL */
	GskPath *outline_clip_path;
	/* an EdgeEffect stretched this view once: it draws into its own snapshot from then on (see snapshot) */
	gboolean may_stretch;
	/* the view draws render nodes: they are resolved after its draw (GskCanvas.deferred_children) */
	gboolean defers_render_nodes;
	/* the view's matrix has no inverse (scale 0): laid out without it and not drawn (see native_layout()) */
	gboolean singular_matrix;
	/* last allocation of the wrapper widget, to invalidate the cached draw on a size change */
	int gtk_allocated_width;
	int gtk_allocated_height;
	/* recorded GskRenderNode of the view's Java draw; reused while nothing invalidated it. The node is in the
	 * view's own coordinates: transforms, clips, opacity and animation are applied by wrapper_widget_snapshot()
	 * around it. Set ATL_DISABLE_CUSTOM_DRAW_CACHE to turn it off. */
	GskRenderNode *cached_draw_node;
	gboolean cached_draw_valid;
	guint draw_cache_generation;
	gboolean in_snapshot;
};

struct _WrapperWidgetClass {
	GtkWidgetClass parent_class;
};

extern GtkWidget *currently_unmapping;
/* the window that currently_unmapping was attached to */
extern GtkRoot *currently_unmapping_root;

GtkWidget *wrapper_widget_new(void);
void wrapper_widget_set_child(WrapperWidget *parent, GtkWidget *child);
void wrapper_widget_set_jobject(WrapperWidget *wrapper, JNIEnv *env, jobject jobj);
void wrapper_widget_draw_through_java(WrapperWidget *wrapper, JNIEnv *env);
void wrapper_widget_queue_draw(WrapperWidget *wrapper);
/* discard the cached Java draw of this wrapper and its ancestor wrappers (content changed), or only of the
 * ancestors (an outer state of this wrapper changed: position, clip, visibility, opacity, shadow) */
void wrapper_widget_invalidate_draw_cache(WrapperWidget *wrapper);
void wrapper_widget_invalidate_ancestor_draw_caches(WrapperWidget *wrapper);
/* find the nearest WrapperWidget of a GTK widget and invalidate it and its ancestors */
void wrapper_widget_invalidate_draw_cache_for_widget(GtkWidget *widget);
/* discard every cached draw (after a GTK theme/CSS/GtkSettings change) and redraw them */
void wrapper_widget_invalidate_all_draw_caches(void);
void wrapper_widget_set_layout_params(WrapperWidget *wrapper, int width, int height);
void wrapper_widget_add_key_controller(WrapperWidget *wrapper, gboolean focus_only);
/* the Android key code and meta state of a GTK key event */
int atl_android_key_code(GtkEventControllerKey *controller, guint keyval, guint keycode);
int atl_android_meta_state(GdkModifierType state);
int atl_android_unicode_char(guint keyval);
void wrapper_widget_set_background(WrapperWidget *wrapper, GdkPaintable *paintable);
gboolean wrapper_widget_lets_pointer_through(WrapperWidget *wrapper);
void wrapper_widget_set_shadow(WrapperWidget *wrapper, graphene_rect_t *rect, float radius, float z, float alpha);
void wrapper_widget_set_outline_clip(WrapperWidget *wrapper, gboolean enabled, graphene_rect_t *rect, float radius, GskPath *path);
void wrapper_widget_snapshot_shadow(GtkWidget *parent, GtkWidget *child, GdkSnapshot *snapshot);
void atl_snapshot_shadow(GdkSnapshot *snapshot, const graphene_rect_t *rect, float radius, float z, const GdkRGBA *ambient_color,
                         const GdkRGBA *spot_color, float light_x, float light_y, float light_z, float light_radius, gboolean transparent);
void wrapper_widget_consume_touch_events(WrapperWidget *wrapper);
void wrapper_widget_register_invalidation_listener(WrapperWidget *wrapper);
void wrapper_widget_set_animating(WrapperWidget *wrapper, gboolean animating);
GskRenderNode *atl_stretch_node(GskRenderNode *node, float width, float height, float stretch_x, float stretch_y);

void _setOnTouchListener(JNIEnv *env, jobject this, GtkWidget *widget);

#endif
