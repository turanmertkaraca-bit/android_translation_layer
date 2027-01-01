#include <gtk/gtk.h>
#include <arpa/inet.h>
#include <string.h>
#include <webp/decode.h>

#include "../defines.h"
#include "../util.h"
#include "NinePatchPaintable.h"

#include "../generated_headers/android_graphics_BitmapFactory.h"

/* the mime type of the encoded image, as AOSP's SkCodec::getEncodedFormat() gives it to BitmapFactory;
 * NULL when the signature is not one of the formats ATL decodes */
static const char *detect_mime_type(const guint8 *data, gsize size)
{
	static const guint8 png_signature[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };

	if (size >= sizeof(png_signature) && !memcmp(data, png_signature, sizeof(png_signature)))
		return "image/png";
	if (size >= 3 && data[0] == 0xff && data[1] == 0xd8 && data[2] == 0xff)
		return "image/jpeg";
	if (size >= 6 && (!memcmp(data, "GIF87a", 6) || !memcmp(data, "GIF89a", 6)))
		return "image/gif";
	if (size >= 12 && !memcmp(data, "RIFF", 4) && !memcmp(data + 8, "WEBP", 4))
		return "image/webp";
	if (size >= 2 && data[0] == 'B' && data[1] == 'M')
		return "image/bmp";
	if (size >= 4 && data[0] == 0 && data[1] == 0 && (data[2] == 1 || data[2] == 2) && data[3] == 0)
		return "image/x-ico";
	if (size >= 4 && (!memcmp(data, "II*\0", 4) || !memcmp(data, "MM\0*", 4)))
		return "image/tiff";
	return NULL;
}

/* BitmapFactory.Options.outMimeType: the mime type of a successfully decoded image, null for an unknown
 * format or a failed decode */
static void set_out_mime_type(JNIEnv *env, jobject opts, const char *mime)
{
	if (!opts)
		return;
	jclass opts_class = (*env)->GetObjectClass(env, opts);
	jfieldID field = (*env)->GetFieldID(env, opts_class, "outMimeType", "Ljava/lang/String;");
	if (!field) {
		(*env)->ExceptionClear(env);
		(*env)->DeleteLocalRef(env, opts_class);
		return;
	}
	if (mime) {
		jstring jmime = (*env)->NewStringUTF(env, mime);
		if (jmime) {
			(*env)->SetObjectField(env, opts, field, jmime);
			(*env)->DeleteLocalRef(env, jmime);
		} else {
			(*env)->ExceptionClear(env);
		}
	} else {
		(*env)->SetObjectField(env, opts, field, NULL);
	}
	(*env)->DeleteLocalRef(env, opts_class);
}

/* BitmapFactory.Options.outWidth/outHeight for a bounds-only decode */
static void set_out_size(JNIEnv *env, jobject opts, jint width, jint height)
{
	if (!opts)
		return;
	jclass opts_class = (*env)->GetObjectClass(env, opts);
	(*env)->SetIntField(env, opts, (*env)->GetFieldID(env, opts_class, "outWidth", "I"), width);
	(*env)->SetIntField(env, opts, (*env)->GetFieldID(env, opts_class, "outHeight", "I"), height);
	(*env)->DeleteLocalRef(env, opts_class);
}

/* BitmapFactory.Options.outConfig for a bounds-only decode, named like Bitmap.Config's enum constants */
static void set_out_config(JNIEnv *env, jobject opts, const char *config_name)
{
	if (!opts)
		return;
	jclass opts_class = (*env)->GetObjectClass(env, opts);
	jfieldID field = (*env)->GetFieldID(env, opts_class, "outConfig", "Landroid/graphics/Bitmap$Config;");
	if (!field) {
		(*env)->ExceptionClear(env);
		(*env)->DeleteLocalRef(env, opts_class);
		return;
	}
	jclass config_class = (*env)->FindClass(env, "android/graphics/Bitmap$Config");
	if (!config_class) {
		(*env)->ExceptionClear(env);
		(*env)->DeleteLocalRef(env, opts_class);
		return;
	}
	jfieldID config_field = (*env)->GetStaticFieldID(env, config_class, config_name, "Landroid/graphics/Bitmap$Config;");
	if (config_field) {
		jobject config = (*env)->GetStaticObjectField(env, config_class, config_field);
		if (config) {
			(*env)->SetObjectField(env, opts, field, config);
			(*env)->DeleteLocalRef(env, config);
		}
	} else {
		(*env)->ExceptionClear(env);
	}
	(*env)->DeleteLocalRef(env, config_class);
	(*env)->DeleteLocalRef(env, opts_class);
}

struct _JavaInputStream {
	GInputStream parent_instance;

	jobject is;
	jbyteArray storage;
	int storage_size;
};

G_DECLARE_FINAL_TYPE(JavaInputStream, java_input_stream, ATL, JAVA_INPUT_STREAM, GInputStream);

static gssize java_input_stream_read(GInputStream *gstream, void *buffer, gsize count, GCancellable *cancellable, GError **error)
{
	JavaInputStream *stream = ATL_JAVA_INPUT_STREAM(gstream);
	JNIEnv *env = get_jni_env();

	count = MIN(count, stream->storage_size);

	jint n = J__InputStream__read(env, stream->is, stream->storage, 0, count);
	/* like AOSP's JavaInputStreamAdaptor: an exception thrown by the stream is logged and cleared (calling any
	 * further JNI function with it pending aborts the runtime) and the read fails, so decodeStream returns null */
	if ((*env)->ExceptionCheck(env)) {
		(*env)->ExceptionDescribe(env);
		(*env)->ExceptionClear(env);
		g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED, "InputStream.read threw an exception");
		return -1;
	}
	if (n < 0) { // end of stream
		return 0;
	}
	count = n;
	if (count > 0) {
		(*env)->GetByteArrayRegion(env, stream->storage, 0, (jsize)count, (jbyte *)buffer);
		if ((*env)->ExceptionCheck(env)) {
			(*env)->ExceptionClear(env);
			g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED, "no access to the decode buffer");
			return -1;
		}
	}

	return count;
}

static void java_input_stream_class_init(JavaInputStreamClass *klass)
{
	klass->parent_class.read_fn = java_input_stream_read;
}

static void java_input_stream_init(JavaInputStream *self)
{
}

G_DEFINE_TYPE(JavaInputStream, java_input_stream, G_TYPE_INPUT_STREAM)

static GInputStream *java_input_stream_new(JNIEnv *env, jobject is, jbyteArray storage)
{
	JavaInputStream *stream = g_object_new(java_input_stream_get_type(), NULL);
	stream->is = is;
	stream->storage = storage;
	stream->storage_size = (*env)->GetArrayLength(env, storage);
	return &stream->parent_instance;
}

/* Like AOSP's decoder (which hands the "npTc" chunk to the Bitmap, frameworks/base/libs/hwui/jni/
 * BitmapFactory.cpp), find the 9-patch chunk of a PNG. It comes before the image data, so the scan
 * stops at IDAT. The bytes can come from untrusted sources: every length is checked against the
 * data, and the chunk is limited to 1 MB. Returns a byte[] without the CRC, or NULL.
 * Like AOSP's NinePatchPeeker::readChunk() the chunk must have its serialized size, and the byte[] holds it
 * deserialized (wasDeserialized set, the offsets of the arrays filled in) and in device byte order
 * (Res_png_9patch::fileToDevice()): Bitmap.getNinePatchChunk() gives apps that form, e.g. Chrome's
 * ResourceManager reads padding and divs from it. */
static jbyteArray find_ninepatch_chunk(JNIEnv *env, GBytes *bytes)
{
	gsize size;
	const guint8 *data = g_bytes_get_data(bytes, &size);
	static const guint8 signature[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };
	gsize pos = 8;

	if (size < 8 || memcmp(data, signature, 8))
		return NULL;
	while (size - pos >= 12) { // length, type, (data), crc
		guint32 length = ((guint32)data[pos] << 24) | ((guint32)data[pos + 1] << 16) | ((guint32)data[pos + 2] << 8) | data[pos + 3];
		const guint8 *type = data + pos + 4;

		if (!memcmp(type, "IDAT", 4) || !memcmp(type, "IEND", 4))
			return NULL;
		if (length > size - pos - 12)
			return NULL;
		if (!memcmp(type, "npTc", 4)) {
			if (length > 1024 * 1024)
				return NULL;
			if (length < sizeof(struct Res_png_9patch))
				return NULL;
			const struct Res_png_9patch *file = (const struct Res_png_9patch *)(data + pos + 8);
			guint32 serialized = sizeof(struct Res_png_9patch) + 4 * ((guint32)file->numXDivs + file->numYDivs + file->numColors);
			if (length != serialized)
				return NULL;
			struct Res_png_9patch *patch = g_memdup2(file, length);
			patch->wasDeserialized = 1; // Res_png_9patch::deserialize()
			patch->xDivsOffset = sizeof(struct Res_png_9patch);
			patch->yDivsOffset = patch->xDivsOffset + patch->numXDivs * sizeof(int32_t);
			patch->colorsOffset = patch->yDivsOffset + patch->numYDivs * sizeof(int32_t);
			uint32_t *values = (uint32_t *)(patch + 1); // fileToDevice(): xDivs, yDivs and colors follow each other
			for (guint32 i = 0; i < (guint32)patch->numXDivs + patch->numYDivs + patch->numColors; i++)
				values[i] = ntohl(values[i]);
			patch->paddingLeft = ntohl(patch->paddingLeft);
			patch->paddingRight = ntohl(patch->paddingRight);
			patch->paddingTop = ntohl(patch->paddingTop);
			patch->paddingBottom = ntohl(patch->paddingBottom);
			jbyteArray chunk = (*env)->NewByteArray(env, length);
			if (chunk)
				(*env)->SetByteArrayRegion(env, chunk, 0, length, (const jbyte *)patch);
			g_free(patch);
			return chunk;
		}
		pos += 12 + (gsize)length;
	}
	return NULL;
}

/* AOSP NinePatchPeeker::getPadding(): the padding of the 9-patch chunk (paddingLeft/Right/Top/Bottom, already in
 * device byte order, see find_ninepatch_chunk()) goes to the Rect, -1 for every side without a chunk. The chunk is not
 * scaled here, the NinePatchDrawable scales the padding to the density it is shown at. */
static void set_padding(JNIEnv *env, jobject rect, jbyteArray chunk)
{
	int32_t values[4] = { -1, -1, -1, -1 }; // left, top, right, bottom
	jbyte raw[sizeof(struct Res_png_9patch)];

	if (chunk && (*env)->GetArrayLength(env, chunk) >= (jsize)sizeof(raw)) {
		(*env)->GetByteArrayRegion(env, chunk, 0, sizeof(raw), raw);
		const struct Res_png_9patch *patch = (const struct Res_png_9patch *)raw;
		values[0] = patch->paddingLeft;
		values[1] = patch->paddingTop;
		values[2] = patch->paddingRight;
		values[3] = patch->paddingBottom;
	}
	jclass rect_class = (*env)->GetObjectClass(env, rect);
	(*env)->SetIntField(env, rect, (*env)->GetFieldID(env, rect_class, "left", "I"), values[0]);
	(*env)->SetIntField(env, rect, (*env)->GetFieldID(env, rect_class, "top", "I"), values[1]);
	(*env)->SetIntField(env, rect, (*env)->GetFieldID(env, rect_class, "right", "I"), values[2]);
	(*env)->SetIntField(env, rect, (*env)->GetFieldID(env, rect_class, "bottom", "I"), values[3]);
}

/* the sample factor is rounded down to the nearest power of two, as AOSP's decoder does */
static int sample_factor(int sample)
{
	int factor = 1;
	while (factor <= sample / 2)
		factor *= 2;
	return factor;
}

/* the header of a WebP image decoded in process by libwebp; animated WebP keeps using the gdk-pixbuf loader, which
 * decodes the first frame as before */
typedef struct {
	int width;
	int height;
	gboolean has_alpha;
} WebPInfo;

static gboolean get_webp_info(const guint8 *data, gsize size, WebPInfo *info)
{
	WebPBitstreamFeatures features;

	if (!data || WebPGetFeatures(data, size, &features) != VP8_STATUS_OK)
		return FALSE;
	if (features.has_animation || features.width <= 0 || features.height <= 0)
		return FALSE;
	info->width = features.width;
	info->height = features.height;
	info->has_alpha = features.has_alpha != 0;
	return TRUE;
}

/* libwebp decodes and scales in one pass; the pixels go straight into the GdkMemoryTexture, premultiplied like
 * Skia's bitmaps (MODE_rgbA) when the image has alpha, tightly packed RGB when it does not */
static GdkTexture *decode_webp(const guint8 *data, gsize size, const WebPInfo *info, int factor)
{
	WebPDecoderConfig config;
	int width = MAX(info->width / factor, 1);
	int height = MAX(info->height / factor, 1);
	int channels = info->has_alpha ? 4 : 3;
	GdkMemoryFormat format;

	if (width > G_MAXINT / channels)
		return NULL;
	gsize stride = (gsize)width * channels;
	if ((gsize)height > G_MAXSIZE / stride)
		return NULL;
	gsize pixel_size = stride * height;
	if (!WebPInitDecoderConfig(&config))
		return NULL;
	if (factor > 1) {
		config.options.use_scaling = 1;
		config.options.scaled_width = width;
		config.options.scaled_height = height;
	}
	if (info->has_alpha) {
		config.output_buffer.colorspace = MODE_rgbA;
		format = GDK_MEMORY_R8G8B8A8_PREMULTIPLIED;
	} else {
		config.output_buffer.colorspace = MODE_RGB;
		format = GDK_MEMORY_R8G8B8;
	}
	guint8 *pixels = g_try_malloc(pixel_size);
	if (!pixels)
		return NULL;
	config.output_buffer.is_external_memory = 1;
	config.output_buffer.width = width;
	config.output_buffer.height = height;
	config.output_buffer.u.RGBA.rgba = pixels;
	config.output_buffer.u.RGBA.stride = (int)stride;
	config.output_buffer.u.RGBA.size = pixel_size;
	if (WebPDecode(data, size, &config) != VP8_STATUS_OK) {
		g_free(pixels);
		return NULL;
	}
	GBytes *bytes = g_bytes_new_take(pixels, pixel_size);
	GdkTexture *texture = gdk_memory_texture_new(width, height, format, bytes, stride);
	g_bytes_unref(bytes);
	return texture;
}

/* AOSP BitmapFactory.cpp doDecode(): a grayscale image (SkAndroidCodec::computeOutputColorType() gives kGray_8 for an
 * ALPHA_8 request) is decoded into an ALPHA_8 bitmap, its gray values become the alpha. A sample factor picks every
 * factor-th pixel from factor / 2 on, like Skia's sampled decode (SkSampler) */
static GdkTexture *gray_to_alpha(GdkTexture *gray, int factor)
{
	int src_width = gdk_texture_get_width(gray);
	int src_height = gdk_texture_get_height(gray);
	int width = MAX(src_width / factor, 1);
	int height = MAX(src_height / factor, 1);
	GdkTextureDownloader *downloader = gdk_texture_downloader_new(gray);
	gdk_texture_downloader_set_format(downloader, GDK_MEMORY_G8);
	gsize stride;
	GBytes *src = gdk_texture_downloader_download_bytes(downloader, &stride);
	gdk_texture_downloader_free(downloader);
	if (factor > 1) {
		const guchar *data = g_bytes_get_data(src, NULL);
		guchar *pixels = g_malloc(width * height);
		for (int y = 0; y < height; y++)
			for (int x = 0; x < width; x++)
				pixels[y * width + x] = data[MIN(y * factor + factor / 2, src_height - 1) * stride + MIN(x * factor + factor / 2, src_width - 1)];
		g_bytes_unref(src);
		src = g_bytes_new_take(pixels, width * height);
		stride = width;
	}
	GdkTexture *alpha = gdk_memory_texture_new(width, height, GDK_MEMORY_A8, src, stride);
	g_bytes_unref(src);
	return alpha;
}

static jlong decode_bytes(JNIEnv *env, GBytes *bytes, jobject outPadding, jobject opts, jobjectArray outNinePatchChunk)
{
	gsize data_size;
	const guint8 *data = g_bytes_get_data(bytes, &data_size);
	const char *mime = detect_mime_type(data, data_size);

	jbyteArray chunk = NULL;
	if (outNinePatchChunk || outPadding) {
		chunk = find_ninepatch_chunk(env, bytes);
		if (chunk && outNinePatchChunk)
			(*env)->SetObjectArrayElement(env, outNinePatchChunk, 0, chunk);
	}

	/* honour Options.inSampleSize like AOSP: subsample the image by a power of two so an image
	 * loader (Coil/Glide) gets the smaller bitmap it asked for and does not keep the full-size one.
	 * inJustDecodeBounds only wants the full dimensions, so it is left unscaled. */
	int sample = 1;
	jboolean bounds_only = JNI_FALSE;
	jboolean want_alpha = JNI_FALSE;
	jboolean prefer_rgb565 = JNI_FALSE;
	if (opts) {
		jclass opts_class = (*env)->GetObjectClass(env, opts);
		bounds_only = (*env)->GetBooleanField(env, opts, (*env)->GetFieldID(env, opts_class, "inJustDecodeBounds", "Z"));
		if (!bounds_only)
			sample = (*env)->GetIntField(env, opts, (*env)->GetFieldID(env, opts_class, "inSampleSize", "I"));
		jclass config_class = (*env)->FindClass(env, "android/graphics/Bitmap$Config");
		jobject alpha_8 = (*env)->GetStaticObjectField(env, config_class, (*env)->GetStaticFieldID(env, config_class, "ALPHA_8", "Landroid/graphics/Bitmap$Config;"));
		jobject rgb_565 = (*env)->GetStaticObjectField(env, config_class, (*env)->GetStaticFieldID(env, config_class, "RGB_565", "Landroid/graphics/Bitmap$Config;"));
		jobject config = (*env)->GetObjectField(env, opts, (*env)->GetFieldID(env, opts_class, "inPreferredConfig", "Landroid/graphics/Bitmap$Config;"));
		want_alpha = (*env)->IsSameObject(env, config, alpha_8);
		prefer_rgb565 = (*env)->IsSameObject(env, config, rgb_565);
	}

	if (outPadding && !bounds_only) // like AOSP, a decode of the bounds leaves the padding alone
		set_padding(env, outPadding, chunk);

	int factor = sample_factor(sample);

	/* WebP is decoded in process by libwebp, including a scaled decode for inSampleSize and a header-only
	 * decode for inJustDecodeBounds. gdk-pixbuf may hand WebP to a sandboxed loader process, fall back to it
	 * if libwebp cannot decode the image. For inPreferredConfig=ALPHA_8 leave the pixels to the gdk-pixbuf /
	 * gray_to_alpha path below, which turns a grayscale image into an ALPHA_8 texture. */
	WebPInfo webp_info;
	gboolean webp = mime && !strcmp(mime, "image/webp") && get_webp_info(data, data_size, &webp_info);
	if (webp && bounds_only) {
		set_out_size(env, opts, webp_info.width, webp_info.height);
		/* the same config BitmapFactory.decodeStreamInternal() picks for the decoded texture */
		set_out_config(env, opts, prefer_rgb565 && !webp_info.has_alpha ? "RGB_565" : "ARGB_8888");
		set_out_mime_type(env, opts, mime);
		return 1; // BOUNDS_ONLY_TEXTURE: BitmapFactory.java skips making a Bitmap
	}
	if (webp && !want_alpha) {
		GdkTexture *texture = decode_webp(data, data_size, &webp_info, factor);
		if (texture) {
			set_out_mime_type(env, opts, mime);
			return _INTPTR(texture);
		}
	}

	/* GTK decodes PNG, JPEG and TIFF itself, in process. gdk-pixbuf may hand every image to a sandboxed
	 * loader process (glycin), which costs about a millisecond even for a small icon, and apps decode
	 * many of those while they inflate a layout. */
	if (sample <= 1 || want_alpha) {
		GdkTexture *texture = gdk_texture_new_from_bytes(bytes, NULL);
		if (texture && want_alpha && gdk_texture_get_format(texture) == GDK_MEMORY_G8) {
			GdkTexture *alpha = gray_to_alpha(texture, factor);
			g_object_unref(texture);
			set_out_mime_type(env, opts, mime);
			return _INTPTR(alpha);
		}
		if (texture && sample <= 1) {
			set_out_mime_type(env, opts, mime);
			return _INTPTR(texture);
		}
		g_clear_object(&texture);
	}

	GInputStream *memory_stream = g_memory_input_stream_new_from_bytes(bytes);
	GError *error = NULL;
	GdkPixbuf *pixbuf = gdk_pixbuf_new_from_stream(memory_stream, NULL, &error);
	g_object_unref(memory_stream);

	/* like AOSP's decoder (nullObjectReturn() in BitmapFactory.cpp): data that cannot be decoded
	 * logs a line and gives no bitmap, so decodeStream() returns null */
	if (!pixbuf) {
		fprintf(stderr, "--- BitmapFactory: failed to decode image: %s\n", error ? error->message : "unknown error");
		g_clear_error(&error);
		return 0;
	}

	if (sample > 1) {
		int width = gdk_pixbuf_get_width(pixbuf) / factor;
		int height = gdk_pixbuf_get_height(pixbuf) / factor;
		GdkPixbuf *scaled = gdk_pixbuf_scale_simple(pixbuf, width < 1 ? 1 : width, height < 1 ? 1 : height, GDK_INTERP_BILINEAR);
		if (scaled) {
			g_object_unref(pixbuf);
			pixbuf = scaled;
		}
	}

	GdkTexture *texture = gdk_texture_new_for_pixbuf(pixbuf);
	g_object_unref(pixbuf);
	set_out_mime_type(env, opts, mime);
	return _INTPTR(texture);
}

JNIEXPORT jlong JNICALL Java_android_graphics_BitmapFactory_nativeDecodeStream(JNIEnv *env, jclass, jobject is, jbyteArray storage, jobject outPadding, jobject opts, jobjectArray outNinePatchChunk)
{
	set_out_mime_type(env, opts, NULL);
	GInputStream *stream = java_input_stream_new(env, is, storage);
	GOutputStream *memory = g_memory_output_stream_new_resizable();
	gssize spliced = g_output_stream_splice(memory, stream, G_OUTPUT_STREAM_SPLICE_CLOSE_SOURCE | G_OUTPUT_STREAM_SPLICE_CLOSE_TARGET, NULL, NULL);
	g_object_unref(stream);
	if (spliced < 0) { // the stream failed (AOSP: the decoder fails, decodeStream returns null)
		g_object_unref(memory);
		return 0;
	}
	GBytes *bytes = g_memory_output_stream_steal_as_bytes(G_MEMORY_OUTPUT_STREAM(memory));
	g_object_unref(memory);

	jlong texture = decode_bytes(env, bytes, outPadding, opts, outNinePatchChunk);
	g_bytes_unref(bytes);
	return texture;
}

JNIEXPORT jlong JNICALL Java_android_graphics_BitmapFactory_nativeDecodeByteArrayTexture(JNIEnv *env, jclass, jbyteArray data, jint offset, jint length, jobject opts, jobjectArray outNinePatchChunk)
{
	set_out_mime_type(env, opts, NULL);
	if (!data)
		return 0;
	jsize array_length = (*env)->GetArrayLength(env, data);
	if (offset < 0 || length < 0 || offset > array_length || length > array_length - offset)
		return 0;
	guint8 *buffer = g_try_malloc(length > 0 ? (gsize)length : 1);
	if (!buffer)
		return 0;
	if (length > 0) {
		(*env)->GetByteArrayRegion(env, data, offset, length, (jbyte *)buffer);
		if ((*env)->ExceptionCheck(env)) {
			(*env)->ExceptionClear(env);
			g_free(buffer);
			return 0;
		}
	}
	GBytes *bytes = g_bytes_new_take(buffer, length);
	jlong texture = decode_bytes(env, bytes, NULL, opts, outNinePatchChunk);
	g_bytes_unref(bytes);
	return texture;
}

JNIEXPORT jboolean JNICALL Java_android_graphics_BitmapFactory_nativeIsAlpha8(JNIEnv *env, jclass, jlong texture_ptr)
{
	return gdk_texture_get_format(GDK_TEXTURE(_PTR(texture_ptr))) == GDK_MEMORY_A8;
}
