/* //device/java/android/com/google/android/gles_jni/GLImpl.java
**
** Copyright 2006, The Android Open Source Project
**
** Licensed under the Apache License, Version 2.0 (the "License");
** you may not use this file except in compliance with the License.
** You may obtain a copy of the License at
**
**     http://www.apache.org/licenses/LICENSE-2.0
**
** Unless required by applicable law or agreed to in writing, software
** distributed under the License is distributed on an "AS IS" BASIS,
** WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
** See the License for the specific language governing permissions and
** limitations under the License.
*/

// This source file is automatically generated

package com.google.android.gles_jni;

/*import android.app.AppGlobals;
import android.content.pm.ApplicationInfo;
import android.content.pm.IPackageManager;*/
import android.opengl.GLES10;
import android.opengl.GLES10Ext;
import android.opengl.GLES11;
import android.opengl.GLES11Ext;
import android.opengl.GLES20;
/*import android.os.Build;
import android.os.UserHandle;
import android.util.Log;
*/
import java.nio.Buffer;
import javax.microedition.khronos.opengles.GL10;
import javax.microedition.khronos.opengles.GL10Ext;
import javax.microedition.khronos.opengles.GL11;
import javax.microedition.khronos.opengles.GL11Ext;
import javax.microedition.khronos.opengles.GL11ExtensionPack;

public class GLImpl implements GL10, GL10Ext, GL11, GL11Ext, GL11ExtensionPack {
	// Private accessors for native code

	/*native private static void _nativeClassInit();
	static {
	    _nativeClassInit();
	}*/

	Buffer _colorPointer = null;
	Buffer _normalPointer = null;
	Buffer _texCoordPointer = null;
	Buffer _vertexPointer = null;
	Buffer _pointSizePointerOES = null;
	Buffer _matrixIndexPointerOES = null;
	Buffer _weightPointerOES = null;

	private boolean haveCheckedExtensions;
	private boolean have_OES_blend_equation_separate;
	private boolean have_OES_blend_subtract;
	private boolean have_OES_framebuffer_object;
	private boolean have_OES_texture_cube_map;

	public GLImpl() {
	}

	public void glGetPointerv(int pname, java.nio.Buffer[] params) {
		throw new UnsupportedOperationException("glGetPointerv");
	}

	/*private static boolean allowIndirectBuffers(String appName) {
	    boolean result = false;
	    int version = 0;
	    IPackageManager pm = AppGlobals.getPackageManager();
	    try {
		ApplicationInfo applicationInfo = pm.getApplicationInfo(appName, 0, UserHandle.myUserId());
		if (applicationInfo != null) {
		    version = applicationInfo.targetSdkVersion;
		}
	    } catch (android.os.RemoteException e) {
		// ignore
	    }
	    Log.e("OpenGLES", String.format(
		"Application %s (SDK target %d) called a GL11 Pointer method with an indirect Buffer.",
		appName, version));
	    if (version <= Build.VERSION_CODES.CUPCAKE) {
		result = true;
	    }
	    return result;
	}*/

	/* FIXME - actually hook these up */

	// C function void glActiveTexture ( GLenum texture )

	public void glActiveTexture(int texture) {
		GLES10.glActiveTexture(texture);
	}

	// C function void glAlphaFunc ( GLenum func, GLclampf ref )

	public void glAlphaFunc(int func, float ref) {
		GLES10.glAlphaFunc(func, ref);
	}

	// C function void glAlphaFuncx ( GLenum func, GLclampx ref )

	public void glAlphaFuncx(int func, int ref) {
		GLES10.glAlphaFuncx(func, ref);
	}

	// C function void glBindTexture ( GLenum target, GLuint texture )

	public void glBindTexture(
	    int target,
	    int texture) {
		GLES10.glBindTexture(target, texture);
	}

	// C function void glBlendFunc ( GLenum sfactor, GLenum dfactor )

	public native void glBlendFunc(
	    int sfactor,
	    int dfactor);

	// C function void glClear ( GLbitfield mask )

	public void glClear(
	    int mask) {
		GLES10.glClear(mask);
	}

	// C function void glClearColor ( GLclampf red, GLclampf green, GLclampf blue, GLclampf alpha )

	public void glClearColor(
	    float red,
	    float green,
	    float blue,
	    float alpha) {
		GLES10.glClearColor(red, green, blue, alpha);
	}

	// C function void glClearColorx ( GLclampx red, GLclampx green, GLclampx blue, GLclampx alpha )

	public void glClearColorx(int red, int green, int blue, int alpha) {
		GLES10.glClearColorx(red, green, blue, alpha);
	}

	// C function void glClearDepthf ( GLclampf depth )

	public void glClearDepthf(float depth) {
		GLES10.glClearDepthf(depth);
	}

	// C function void glClearDepthx ( GLclampx depth )

	public void glClearDepthx(int depth) {
		GLES10.glClearDepthx(depth);
	}

	// C function void glClearStencil ( GLint s )

	public void glClearStencil(int s) {
		GLES10.glClearStencil(s);
	}

	// C function void glClientActiveTexture ( GLenum texture )

	public void glClientActiveTexture(int texture) {
		GLES10.glClientActiveTexture(texture);
	}

	// C function void glColor4f ( GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha )

	public native void glColor4f(
	    float red,
	    float green,
	    float blue,
	    float alpha);

	// C function void glColor4x ( GLfixed red, GLfixed green, GLfixed blue, GLfixed alpha )

	public void glColor4x(int red, int green, int blue, int alpha) {
		GLES10.glColor4x(red, green, blue, alpha);
	}

	// C function void glColorMask ( GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha )

	public void glColorMask(boolean red, boolean green, boolean blue, boolean alpha) {
		GLES10.glColorMask(red, green, blue, alpha);
	}

	// C function void glColorPointer ( GLint size, GLenum type, GLsizei stride, const GLvoid *pointer )

	private native void glColorPointerBounds(
	    int size,
	    int type,
	    int stride,
	    java.nio.Buffer pointer,
	    int remaining);

	public void glColorPointer(
	    int size,
	    int type,
	    int stride,
	    java.nio.Buffer pointer) {
		glColorPointerBounds(
		    size,
		    type,
		    stride,
		    pointer,
		    pointer.remaining());
		if ((size == 4)
		    && ((type == GL_FLOAT)
		        || (type == GL_UNSIGNED_BYTE)
		        || (type == GL_FIXED))
		    && (stride >= 0)) {
			_colorPointer = pointer;
		}
	}

	// C function void glCompressedTexImage2D ( GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const GLvoid *data )

	public void glCompressedTexImage2D(int target, int level, int internalformat, int width, int height, int border, int imageSize, java.nio.Buffer data) {
		GLES10.glCompressedTexImage2D(target, level, internalformat, width, height, border, imageSize, data);
	}

	// C function void glCompressedTexSubImage2D ( GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLsizei imageSize, const GLvoid *data )

	public void glCompressedTexSubImage2D(int target, int level, int xoffset, int yoffset, int width, int height, int format, int imageSize, java.nio.Buffer data) {
		GLES10.glCompressedTexSubImage2D(target, level, xoffset, yoffset, width, height, format, imageSize, data);
	}

	// C function void glCopyTexImage2D ( GLenum target, GLint level, GLenum internalformat, GLint x, GLint y, GLsizei width, GLsizei height, GLint border )

	public void glCopyTexImage2D(int target, int level, int internalformat, int x, int y, int width, int height, int border) {
		GLES10.glCopyTexImage2D(target, level, internalformat, x, y, width, height, border);
	}

	// C function void glCopyTexSubImage2D ( GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height )

	public void glCopyTexSubImage2D(int target, int level, int xoffset, int yoffset, int x, int y, int width, int height) {
		GLES10.glCopyTexSubImage2D(target, level, xoffset, yoffset, x, y, width, height);
	}

	// C function void glCullFace ( GLenum mode )

	public void glCullFace(int mode) {
		GLES10.glCullFace(mode);
	}

	// C function void glDeleteTextures ( GLsizei n, const GLuint *textures )

	public void glDeleteTextures(
	    int n,
	    int[] textures,
	    int offset) {
		GLES10.glDeleteTextures(n, textures, offset);
	}

	// C function void glDeleteTextures ( GLsizei n, const GLuint *textures )

	public void glDeleteTextures(
	    int n,
	    java.nio.IntBuffer textures) {
		GLES10.glDeleteTextures(n, textures);
	}

	// C function void glDepthFunc ( GLenum func )

	public void glDepthFunc(int func) {
		GLES10.glDepthFunc(func);
	}

	// C function void glDepthMask ( GLboolean flag )

	public void glDepthMask(boolean flag) {
		GLES10.glDepthMask(flag);
	}

	// C function void glDepthRangef ( GLclampf zNear, GLclampf zFar )

	public void glDepthRangef(float zNear, float zFar) {
		GLES10.glDepthRangef(zNear, zFar);
	}

	// C function void glDepthRangex ( GLclampx zNear, GLclampx zFar )

	public void glDepthRangex(int zNear, int zFar) {
		GLES10.glDepthRangex(zNear, zFar);
	}

	// C function void glDisable ( GLenum cap )

	public void glDisable(
	    int cap) {
		GLES10.glDisable(cap);
	}

	// C function void glDisableClientState ( GLenum array )

	public native void glDisableClientState(
	    int array);

	// C function void glDrawArrays ( GLenum mode, GLint first, GLsizei count )

	public native void glDrawArrays(
	    int mode,
	    int first,
	    int count);

	// C function void glDrawElements ( GLenum mode, GLsizei count, GLenum type, const GLvoid *indices )

	public void glDrawElements(
	    int mode,
	    int count,
	    int type,
	    java.nio.Buffer indices) {
		GLES10.glDrawElements(mode, count, type, indices);
	}

	// C function void glEnable ( GLenum cap )

	public void glEnable(
	    int cap) {
		GLES10.glEnable(cap);
	}

	// C function void glEnableClientState ( GLenum array )

	public native void glEnableClientState(
	    int array);

	// C function void glFinish ( void )

	public void glFinish() {
		GLES10.glFinish();
	}

	// C function void glFlush ( void )

	public void glFlush() {
		GLES10.glFlush();
	}

	// C function void glFogf ( GLenum pname, GLfloat param )

	public void glFogf(int pname, float param) {
		GLES10.glFogf(pname, param);
	}

	// C function void glFogfv ( GLenum pname, const GLfloat *params )

	public void glFogfv(int pname, float[] params, int offset) {
		GLES10.glFogfv(pname, params, offset);
	}

	// C function void glFogfv ( GLenum pname, const GLfloat *params )

	public void glFogfv(int pname, java.nio.FloatBuffer params) {
		GLES10.glFogfv(pname, params);
	}

	// C function void glFogx ( GLenum pname, GLfixed param )

	public void glFogx(int pname, int param) {
		GLES10.glFogx(pname, param);
	}

	// C function void glFogxv ( GLenum pname, const GLfixed *params )

	public void glFogxv(int pname, int[] params, int offset) {
		GLES10.glFogxv(pname, params, offset);
	}

	// C function void glFogxv ( GLenum pname, const GLfixed *params )

	public void glFogxv(int pname, java.nio.IntBuffer params) {
		GLES10.glFogxv(pname, params);
	}

	// C function void glFrontFace ( GLenum mode )

	public void glFrontFace(
	    int mode) {
		GLES10.glFrontFace(mode);
	}

	// C function void glFrustumf ( GLfloat left, GLfloat right, GLfloat bottom, GLfloat top, GLfloat zNear, GLfloat zFar )

	public void glFrustumf(float left, float right, float bottom, float top, float zNear, float zFar) {
		GLES10.glFrustumf(left, right, bottom, top, zNear, zFar);
	}

	// C function void glFrustumx ( GLfixed left, GLfixed right, GLfixed bottom, GLfixed top, GLfixed zNear, GLfixed zFar )

	public void glFrustumx(int left, int right, int bottom, int top, int zNear, int zFar) {
		GLES10.glFrustumx(left, right, bottom, top, zNear, zFar);
	}

	// C function void glGenTextures ( GLsizei n, GLuint *textures )

	public void glGenTextures(
	    int n,
	    int[] textures,
	    int offset) {
		GLES10.glGenTextures(n, textures, offset);
	}

	// C function void glGenTextures ( GLsizei n, GLuint *textures )

	public void glGenTextures(int n, java.nio.IntBuffer textures) {
		GLES10.glGenTextures(n, textures);
	}

	// C function GLenum glGetError ( void )

	public int glGetError() {
		return GLES10.glGetError();
	}

	// C function void glGetIntegerv ( GLenum pname, GLint *params )

	public void glGetIntegerv(int pname, int[] params, int offset) {
		GLES10.glGetIntegerv(pname, params, offset);
	}

	// C function void glGetIntegerv ( GLenum pname, GLint *params )

	public void glGetIntegerv(int pname, java.nio.IntBuffer params) {
		GLES10.glGetIntegerv(pname, params);
	}

	// C function const GLubyte * glGetString ( GLenum name )

	public native String _glGetString(
	    int name);

	public String glGetString(
	    int name) {
		String returnValue;
		returnValue = _glGetString(
		    name);
		return returnValue;
	}

	// C function void glHint ( GLenum target, GLenum mode )

	public native void glHint(
	    int target,
	    int mode);

	// C function void glLightModelf ( GLenum pname, GLfloat param )

	public void glLightModelf(int pname, float param) {
		GLES10.glLightModelf(pname, param);
	}

	// C function void glLightModelfv ( GLenum pname, const GLfloat *params )

	public void glLightModelfv(int pname, float[] params, int offset) {
		GLES10.glLightModelfv(pname, params, offset);
	}

	// C function void glLightModelfv ( GLenum pname, const GLfloat *params )

	public void glLightModelfv(int pname, java.nio.FloatBuffer params) {
		GLES10.glLightModelfv(pname, params);
	}

	// C function void glLightModelx ( GLenum pname, GLfixed param )

	public void glLightModelx(int pname, int param) {
		GLES10.glLightModelx(pname, param);
	}

	// C function void glLightModelxv ( GLenum pname, const GLfixed *params )

	public void glLightModelxv(int pname, int[] params, int offset) {
		GLES10.glLightModelxv(pname, params, offset);
	}

	// C function void glLightModelxv ( GLenum pname, const GLfixed *params )

	public void glLightModelxv(int pname, java.nio.IntBuffer params) {
		GLES10.glLightModelxv(pname, params);
	}

	// C function void glLightf ( GLenum light, GLenum pname, GLfloat param )

	public void glLightf(int light, int pname, float param) {
		GLES10.glLightf(light, pname, param);
	}

	// C function void glLightfv ( GLenum light, GLenum pname, const GLfloat *params )

	public void glLightfv(int light, int pname, float[] params, int offset) {
		GLES10.glLightfv(light, pname, params, offset);
	}

	// C function void glLightfv ( GLenum light, GLenum pname, const GLfloat *params )

	public void glLightfv(int light, int pname, java.nio.FloatBuffer params) {
		GLES10.glLightfv(light, pname, params);
	}

	// C function void glLightx ( GLenum light, GLenum pname, GLfixed param )

	public void glLightx(int light, int pname, int param) {
		GLES10.glLightx(light, pname, param);
	}

	// C function void glLightxv ( GLenum light, GLenum pname, const GLfixed *params )

	public void glLightxv(int light, int pname, int[] params, int offset) {
		GLES10.glLightxv(light, pname, params, offset);
	}

	// C function void glLightxv ( GLenum light, GLenum pname, const GLfixed *params )

	public void glLightxv(int light, int pname, java.nio.IntBuffer params) {
		GLES10.glLightxv(light, pname, params);
	}

	// C function void glLineWidth ( GLfloat width )

	public native void glLineWidth(
	    float width);

	// C function void glLineWidthx ( GLfixed width )

	public void glLineWidthx(int width) {
		GLES10.glLineWidthx(width);
	}

	// C function void glLoadIdentity ( void )

	public native void glLoadIdentity();

	// C function void glLoadMatrixf ( const GLfloat *m )

	public void glLoadMatrixf(float[] m, int offset) {
		GLES10.glLoadMatrixf(m, offset);
	}

	// C function void glLoadMatrixf ( const GLfloat *m )

	public void glLoadMatrixf(java.nio.FloatBuffer m) {
		GLES10.glLoadMatrixf(m);
	}

	// C function void glLoadMatrixx ( const GLfixed *m )

	public void glLoadMatrixx(int[] m, int offset) {
		GLES10.glLoadMatrixx(m, offset);
	}

	// C function void glLoadMatrixx ( const GLfixed *m )

	public void glLoadMatrixx(java.nio.IntBuffer m) {
		GLES10.glLoadMatrixx(m);
	}

	// C function void glLogicOp ( GLenum opcode )

	public void glLogicOp(int opcode) {
		GLES10.glLogicOp(opcode);
	}

	// C function void glMaterialf ( GLenum face, GLenum pname, GLfloat param )

	public void glMaterialf(int face, int pname, float param) {
		GLES10.glMaterialf(face, pname, param);
	}

	// C function void glMaterialfv ( GLenum face, GLenum pname, const GLfloat *params )

	public void glMaterialfv(int face, int pname, float[] params, int offset) {
		GLES10.glMaterialfv(face, pname, params, offset);
	}

	// C function void glMaterialfv ( GLenum face, GLenum pname, const GLfloat *params )

	public void glMaterialfv(int face, int pname, java.nio.FloatBuffer params) {
		GLES10.glMaterialfv(face, pname, params);
	}

	// C function void glMaterialx ( GLenum face, GLenum pname, GLfixed param )

	public void glMaterialx(int face, int pname, int param) {
		GLES10.glMaterialx(face, pname, param);
	}

	// C function void glMaterialxv ( GLenum face, GLenum pname, const GLfixed *params )

	public void glMaterialxv(int face, int pname, int[] params, int offset) {
		GLES10.glMaterialxv(face, pname, params, offset);
	}

	// C function void glMaterialxv ( GLenum face, GLenum pname, const GLfixed *params )

	public void glMaterialxv(int face, int pname, java.nio.IntBuffer params) {
		GLES10.glMaterialxv(face, pname, params);
	}

	// C function void glMatrixMode ( GLenum mode )

	public native void glMatrixMode(
	    int mode);

	// C function void glMultMatrixf ( const GLfloat *m )

	public void glMultMatrixf(float[] m, int offset) {
		GLES10.glMultMatrixf(m, offset);
	}

	// C function void glMultMatrixf ( const GLfloat *m )

	public void glMultMatrixf(java.nio.FloatBuffer m) {
		GLES10.glMultMatrixf(m);
	}

	// C function void glMultMatrixx ( const GLfixed *m )

	public void glMultMatrixx(int[] m, int offset) {
		GLES10.glMultMatrixx(m, offset);
	}

	// C function void glMultMatrixx ( const GLfixed *m )

	public void glMultMatrixx(java.nio.IntBuffer m) {
		GLES10.glMultMatrixx(m);
	}

	// C function void glMultiTexCoord4f ( GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q )

	public void glMultiTexCoord4f(int target, float s, float t, float r, float q) {
		GLES10.glMultiTexCoord4f(target, s, t, r, q);
	}

	// C function void glMultiTexCoord4x ( GLenum target, GLfixed s, GLfixed t, GLfixed r, GLfixed q )

	public void glMultiTexCoord4x(int target, int s, int t, int r, int q) {
		GLES10.glMultiTexCoord4x(target, s, t, r, q);
	}

	// C function void glNormal3f ( GLfloat nx, GLfloat ny, GLfloat nz )

	public void glNormal3f(float nx, float ny, float nz) {
		GLES10.glNormal3f(nx, ny, nz);
	}

	// C function void glNormal3x ( GLfixed nx, GLfixed ny, GLfixed nz )

	public void glNormal3x(int nx, int ny, int nz) {
		GLES10.glNormal3x(nx, ny, nz);
	}

	// C function void glNormalPointer ( GLenum type, GLsizei stride, const GLvoid *pointer )

	private void glNormalPointerBounds(int type, int stride, java.nio.Buffer pointer, int remaining) {
		GLES10.glNormalPointer(type, stride, pointer);
	}

	public void glNormalPointer(
	    int type,
	    int stride,
	    java.nio.Buffer pointer) {
		glNormalPointerBounds(
		    type,
		    stride,
		    pointer,
		    pointer.remaining());
		if (((type == GL_FLOAT)
		     || (type == GL_BYTE)
		     || (type == GL_SHORT)
		     || (type == GL_FIXED))
		    && (stride >= 0)) {
			_normalPointer = pointer;
		}
	}

	// C function void glOrthof ( GLfloat left, GLfloat right, GLfloat bottom, GLfloat top, GLfloat zNear, GLfloat zFar )

	public native void glOrthof(
	    float left,
	    float right,
	    float bottom,
	    float top,
	    float zNear,
	    float zFar);

	// C function void glOrthox ( GLfixed left, GLfixed right, GLfixed bottom, GLfixed top, GLfixed zNear, GLfixed zFar )

	public void glOrthox(int left, int right, int bottom, int top, int zNear, int zFar) {
		GLES10.glOrthox(left, right, bottom, top, zNear, zFar);
	}

	// C function void glPixelStorei ( GLenum pname, GLint param )

	public void glPixelStorei(int pname, int param) {
		GLES10.glPixelStorei(pname, param);
	}

	// C function void glPointSize ( GLfloat size )

	public void glPointSize(float size) {
		GLES10.glPointSize(size);
	}

	// C function void glPointSizex ( GLfixed size )

	public void glPointSizex(int size) {
		GLES10.glPointSizex(size);
	}

	// C function void glPolygonOffset ( GLfloat factor, GLfloat units )

	public void glPolygonOffset(float factor, float units) {
		GLES10.glPolygonOffset(factor, units);
	}

	// C function void glPolygonOffsetx ( GLfixed factor, GLfixed units )

	public void glPolygonOffsetx(int factor, int units) {
		GLES10.glPolygonOffsetx(factor, units);
	}

	// C function void glPopMatrix ( void )

	public void glPopMatrix() {
		GLES10.glPopMatrix();
	}

	// C function void glPushMatrix ( void )

	public void glPushMatrix() {
		GLES10.glPushMatrix();
	}

	// C function void glReadPixels ( GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLvoid *pixels )

	public void glReadPixels(
	    int x,
	    int y,
	    int width,
	    int height,
	    int format,
	    int type,
	    java.nio.Buffer pixels) {
		GLES10.glReadPixels(x, y, width, height, format, type, pixels);
	}

	// C function void glRotatef ( GLfloat angle, GLfloat x, GLfloat y, GLfloat z )

	public void glRotatef(float angle, float x, float y, float z) {
		GLES10.glRotatef(angle, x, y, z);
	}

	// C function void glRotatex ( GLfixed angle, GLfixed x, GLfixed y, GLfixed z )

	public void glRotatex(int angle, int x, int y, int z) {
		GLES10.glRotatex(angle, x, y, z);
	}

	// C function void glSampleCoverage ( GLclampf value, GLboolean invert )

	public void glSampleCoverage(float value, boolean invert) {
		GLES10.glSampleCoverage(value, invert);
	}

	// C function void glSampleCoveragex ( GLclampx value, GLboolean invert )

	public void glSampleCoveragex(int value, boolean invert) {
		GLES10.glSampleCoveragex(value, invert);
	}

	// C function void glScalef ( GLfloat x, GLfloat y, GLfloat z )

	public void glScalef(float x, float y, float z) {
		GLES10.glScalef(x, y, z);
	}

	// C function void glScalex ( GLfixed x, GLfixed y, GLfixed z )

	public void glScalex(int x, int y, int z) {
		GLES10.glScalex(x, y, z);
	}

	// C function void glScissor ( GLint x, GLint y, GLsizei width, GLsizei height )

	public void glScissor(int x, int y, int width, int height) {
		GLES10.glScissor(x, y, width, height);
	}

	// C function void glShadeModel ( GLenum mode )

	public native void glShadeModel(
	    int mode);

	// C function void glStencilFunc ( GLenum func, GLint ref, GLuint mask )

	public void glStencilFunc(int func, int ref, int mask) {
		GLES10.glStencilFunc(func, ref, mask);
	}

	// C function void glStencilMask ( GLuint mask )

	public void glStencilMask(int mask) {
		GLES10.glStencilMask(mask);
	}

	// C function void glStencilOp ( GLenum fail, GLenum zfail, GLenum zpass )

	public void glStencilOp(int fail, int zfail, int zpass) {
		GLES10.glStencilOp(fail, zfail, zpass);
	}

	// C function void glTexCoordPointer ( GLint size, GLenum type, GLsizei stride, const GLvoid *pointer )

	private void glTexCoordPointerBounds(int size, int type, int stride, java.nio.Buffer pointer, int remaining) {
		GLES10.glTexCoordPointer(size, type, stride, pointer);
	}

	public void glTexCoordPointer(
	    int size,
	    int type,
	    int stride,
	    java.nio.Buffer pointer) {
		glTexCoordPointerBounds(
		    size,
		    type,
		    stride,
		    pointer,
		    pointer.remaining());
		if (((size == 2)
		     || (size == 3)
		     || (size == 4))
		    && ((type == GL_FLOAT)
		        || (type == GL_BYTE)
		        || (type == GL_SHORT)
		        || (type == GL_FIXED))
		    && (stride >= 0)) {
			_texCoordPointer = pointer;
		}
	}

	// C function void glTexEnvf ( GLenum target, GLenum pname, GLfloat param )

	public void glTexEnvf(int target, int pname, float param) {
		GLES10.glTexEnvf(target, pname, param);
	}

	// C function void glTexEnvfv ( GLenum target, GLenum pname, const GLfloat *params )

	public void glTexEnvfv(int target, int pname, float[] params, int offset) {
		GLES10.glTexEnvfv(target, pname, params, offset);
	}

	// C function void glTexEnvfv ( GLenum target, GLenum pname, const GLfloat *params )

	public void glTexEnvfv(int target, int pname, java.nio.FloatBuffer params) {
		GLES10.glTexEnvfv(target, pname, params);
	}

	// C function void glTexEnvx ( GLenum target, GLenum pname, GLfixed param )

	public void glTexEnvx(int target, int pname, int param) {
		GLES10.glTexEnvx(target, pname, param);
	}

	// C function void glTexEnvxv ( GLenum target, GLenum pname, const GLfixed *params )

	public void glTexEnvxv(int target, int pname, int[] params, int offset) {
		GLES10.glTexEnvxv(target, pname, params, offset);
	}

	// C function void glTexEnvxv ( GLenum target, GLenum pname, const GLfixed *params )

	public void glTexEnvxv(int target, int pname, java.nio.IntBuffer params) {
		GLES10.glTexEnvxv(target, pname, params);
	}

	// C function void glTexImage2D ( GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const GLvoid *pixels )

	public void glTexImage2D(int target, int level, int internalformat, int width, int height, int border, int format, int type, java.nio.Buffer pixels) {
		GLES10.glTexImage2D(target, level, internalformat, width, height, border, format, type, pixels);
	}

	// C function void glTexParameterf ( GLenum target, GLenum pname, GLfloat param )

	public void glTexParameterf(
	    int target,
	    int pname,
	    float param) {
		GLES10.glTexParameterf(target, pname, param);
	}

	// C function void glTexParameterx ( GLenum target, GLenum pname, GLfixed param )

	public void glTexParameterx(int target, int pname, int param) {
		GLES10.glTexParameterx(target, pname, param);
	}

	// C function void glTexSubImage2D ( GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const GLvoid *pixels )

	public void glTexSubImage2D(int target, int level, int xoffset, int yoffset, int width, int height, int format, int type, java.nio.Buffer pixels) {
		GLES10.glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, pixels);
	}

	// C function void glTranslatef ( GLfloat x, GLfloat y, GLfloat z )

	public void glTranslatef(float x, float y, float z) {
		GLES10.glTranslatef(x, y, z);
	}

	// C function void glTranslatex ( GLfixed x, GLfixed y, GLfixed z )

	public void glTranslatex(int x, int y, int z) {
		GLES10.glTranslatex(x, y, z);
	}

	// C function void glVertexPointer ( GLint size, GLenum type, GLsizei stride, const GLvoid *pointer )

	private native void glVertexPointerBounds(
	    int size,
	    int type,
	    int stride,
	    java.nio.Buffer pointer,
	    int remaining);

	public void glVertexPointer(
	    int size,
	    int type,
	    int stride,
	    java.nio.Buffer pointer) {
		glVertexPointerBounds(
		    size,
		    type,
		    stride,
		    pointer,
		    pointer.remaining());
		if (((size == 2)
		     || (size == 3)
		     || (size == 4))
		    && ((type == GL_FLOAT)
		        || (type == GL_BYTE)
		        || (type == GL_SHORT)
		        || (type == GL_FIXED))
		    && (stride >= 0)) {
			_vertexPointer = pointer;
		}
	}

	// C function void glViewport ( GLint x, GLint y, GLsizei width, GLsizei height )

	public void glViewport(
	    int x,
	    int y,
	    int width,
	    int height) {
		GLES10.glViewport(x, y, width, height);
	}

	// C function GLbitfield glQueryMatrixxOES ( GLfixed *mantissa, GLint *exponent )

	public int glQueryMatrixxOES(int[] mantissa, int mantissaOffset, int[] exponent, int exponentOffset) {
		return GLES10Ext.glQueryMatrixxOES(mantissa, mantissaOffset, exponent, exponentOffset);
	}

	// C function GLbitfield glQueryMatrixxOES ( GLfixed *mantissa, GLint *exponent )

	public int glQueryMatrixxOES(java.nio.IntBuffer mantissa, java.nio.IntBuffer exponent) {
		return GLES10Ext.glQueryMatrixxOES(mantissa, exponent);
	}

	// C function void glBindBuffer ( GLenum target, GLuint buffer )

	public void glBindBuffer(int target, int buffer) {
		GLES11.glBindBuffer(target, buffer);
	}

	// C function void glBufferData ( GLenum target, GLsizeiptr size, const GLvoid *data, GLenum usage )

	public void glBufferData(int target, int size, java.nio.Buffer data, int usage) {
		GLES11.glBufferData(target, size, data, usage);
	}

	// C function void glBufferSubData ( GLenum target, GLintptr offset, GLsizeiptr size, const GLvoid *data )

	public void glBufferSubData(int target, int offset, int size, java.nio.Buffer data) {
		GLES11.glBufferSubData(target, offset, size, data);
	}

	// C function void glClipPlanef ( GLenum plane, const GLfloat *equation )

	public void glClipPlanef(int plane, float[] equation, int offset) {
		GLES11.glClipPlanef(plane, equation, offset);
	}

	// C function void glClipPlanef ( GLenum plane, const GLfloat *equation )

	public void glClipPlanef(int plane, java.nio.FloatBuffer equation) {
		GLES11.glClipPlanef(plane, equation);
	}

	// C function void glClipPlanex ( GLenum plane, const GLfixed *equation )

	public void glClipPlanex(int plane, int[] equation, int offset) {
		GLES11.glClipPlanex(plane, equation, offset);
	}

	// C function void glClipPlanex ( GLenum plane, const GLfixed *equation )

	public void glClipPlanex(int plane, java.nio.IntBuffer equation) {
		GLES11.glClipPlanex(plane, equation);
	}

	// C function void glColor4ub ( GLubyte red, GLubyte green, GLubyte blue, GLubyte alpha )

	public void glColor4ub(byte red, byte green, byte blue, byte alpha) {
		GLES11.glColor4ub(red, green, blue, alpha);
	}

	// C function void glColorPointer ( GLint size, GLenum type, GLsizei stride, GLint offset )

	public void glColorPointer(int size, int type, int stride, int offset) {
		GLES11.glColorPointer(size, type, stride, offset);
	}

	// C function void glDeleteBuffers ( GLsizei n, const GLuint *buffers )

	public void glDeleteBuffers(int n, int[] buffers, int offset) {
		GLES11.glDeleteBuffers(n, buffers, offset);
	}

	// C function void glDeleteBuffers ( GLsizei n, const GLuint *buffers )

	public void glDeleteBuffers(int n, java.nio.IntBuffer buffers) {
		GLES11.glDeleteBuffers(n, buffers);
	}

	// C function void glDrawElements ( GLenum mode, GLsizei count, GLenum type, GLint offset )

	public void glDrawElements(int mode, int count, int type, int offset) {
		GLES11.glDrawElements(mode, count, type, offset);
	}

	// C function void glGenBuffers ( GLsizei n, GLuint *buffers )

	public void glGenBuffers(int n, int[] buffers, int offset) {
		GLES11.glGenBuffers(n, buffers, offset);
	}

	// C function void glGenBuffers ( GLsizei n, GLuint *buffers )

	public void glGenBuffers(int n, java.nio.IntBuffer buffers) {
		GLES11.glGenBuffers(n, buffers);
	}

	// C function void glGetBooleanv ( GLenum pname, GLboolean *params )

	public void glGetBooleanv(int pname, boolean[] params, int offset) {
		GLES11.glGetBooleanv(pname, params, offset);
	}

	// C function void glGetBooleanv ( GLenum pname, GLboolean *params )

	public void glGetBooleanv(int pname, java.nio.IntBuffer params) {
		GLES11.glGetBooleanv(pname, params);
	}

	// C function void glGetBufferParameteriv ( GLenum target, GLenum pname, GLint *params )

	public void glGetBufferParameteriv(int target, int pname, int[] params, int offset) {
		GLES11.glGetBufferParameteriv(target, pname, params, offset);
	}

	// C function void glGetBufferParameteriv ( GLenum target, GLenum pname, GLint *params )

	public void glGetBufferParameteriv(int target, int pname, java.nio.IntBuffer params) {
		GLES11.glGetBufferParameteriv(target, pname, params);
	}

	// C function void glGetClipPlanef ( GLenum pname, GLfloat *eqn )

	public void glGetClipPlanef(int pname, float[] eqn, int offset) {
		GLES11.glGetClipPlanef(pname, eqn, offset);
	}

	// C function void glGetClipPlanef ( GLenum pname, GLfloat *eqn )

	public void glGetClipPlanef(int pname, java.nio.FloatBuffer eqn) {
		GLES11.glGetClipPlanef(pname, eqn);
	}

	// C function void glGetClipPlanex ( GLenum pname, GLfixed *eqn )

	public void glGetClipPlanex(int pname, int[] eqn, int offset) {
		GLES11.glGetClipPlanex(pname, eqn, offset);
	}

	// C function void glGetClipPlanex ( GLenum pname, GLfixed *eqn )

	public void glGetClipPlanex(int pname, java.nio.IntBuffer eqn) {
		GLES11.glGetClipPlanex(pname, eqn);
	}

	// C function void glGetFixedv ( GLenum pname, GLfixed *params )

	public void glGetFixedv(int pname, int[] params, int offset) {
		GLES11.glGetFixedv(pname, params, offset);
	}

	// C function void glGetFixedv ( GLenum pname, GLfixed *params )

	public void glGetFixedv(int pname, java.nio.IntBuffer params) {
		GLES11.glGetFixedv(pname, params);
	}

	// C function void glGetFloatv ( GLenum pname, GLfloat *params )

	public void glGetFloatv(
	    int pname,
	    float[] params,
	    int offset) {
		GLES20.glGetFloatv(pname, params, offset);
	}

	// C function void glGetFloatv ( GLenum pname, GLfloat *params )

	public void glGetFloatv(int pname, java.nio.FloatBuffer params) {
		GLES11.glGetFloatv(pname, params);
	}

	// C function void glGetLightfv ( GLenum light, GLenum pname, GLfloat *params )

	public void glGetLightfv(int light, int pname, float[] params, int offset) {
		GLES11.glGetLightfv(light, pname, params, offset);
	}

	// C function void glGetLightfv ( GLenum light, GLenum pname, GLfloat *params )

	public void glGetLightfv(int light, int pname, java.nio.FloatBuffer params) {
		GLES11.glGetLightfv(light, pname, params);
	}

	// C function void glGetLightxv ( GLenum light, GLenum pname, GLfixed *params )

	public void glGetLightxv(int light, int pname, int[] params, int offset) {
		GLES11.glGetLightxv(light, pname, params, offset);
	}

	// C function void glGetLightxv ( GLenum light, GLenum pname, GLfixed *params )

	public void glGetLightxv(int light, int pname, java.nio.IntBuffer params) {
		GLES11.glGetLightxv(light, pname, params);
	}

	// C function void glGetMaterialfv ( GLenum face, GLenum pname, GLfloat *params )

	public void glGetMaterialfv(int face, int pname, float[] params, int offset) {
		GLES11.glGetMaterialfv(face, pname, params, offset);
	}

	// C function void glGetMaterialfv ( GLenum face, GLenum pname, GLfloat *params )

	public void glGetMaterialfv(int face, int pname, java.nio.FloatBuffer params) {
		GLES11.glGetMaterialfv(face, pname, params);
	}

	// C function void glGetMaterialxv ( GLenum face, GLenum pname, GLfixed *params )

	public void glGetMaterialxv(int face, int pname, int[] params, int offset) {
		GLES11.glGetMaterialxv(face, pname, params, offset);
	}

	// C function void glGetMaterialxv ( GLenum face, GLenum pname, GLfixed *params )

	public void glGetMaterialxv(int face, int pname, java.nio.IntBuffer params) {
		GLES11.glGetMaterialxv(face, pname, params);
	}

	// C function void glGetTexEnviv ( GLenum env, GLenum pname, GLint *params )

	public void glGetTexEnviv(int env, int pname, int[] params, int offset) {
		GLES11.glGetTexEnviv(env, pname, params, offset);
	}

	// C function void glGetTexEnviv ( GLenum env, GLenum pname, GLint *params )

	public void glGetTexEnviv(int env, int pname, java.nio.IntBuffer params) {
		GLES11.glGetTexEnviv(env, pname, params);
	}

	// C function void glGetTexEnvxv ( GLenum env, GLenum pname, GLfixed *params )

	public void glGetTexEnvxv(int env, int pname, int[] params, int offset) {
		GLES11.glGetTexEnvxv(env, pname, params, offset);
	}

	// C function void glGetTexEnvxv ( GLenum env, GLenum pname, GLfixed *params )

	public void glGetTexEnvxv(int env, int pname, java.nio.IntBuffer params) {
		GLES11.glGetTexEnvxv(env, pname, params);
	}

	// C function void glGetTexParameterfv ( GLenum target, GLenum pname, GLfloat *params )

	public void glGetTexParameterfv(int target, int pname, float[] params, int offset) {
		GLES11.glGetTexParameterfv(target, pname, params, offset);
	}

	// C function void glGetTexParameterfv ( GLenum target, GLenum pname, GLfloat *params )

	public void glGetTexParameterfv(int target, int pname, java.nio.FloatBuffer params) {
		GLES11.glGetTexParameterfv(target, pname, params);
	}

	// C function void glGetTexParameteriv ( GLenum target, GLenum pname, GLint *params )

	public void glGetTexParameteriv(int target, int pname, int[] params, int offset) {
		GLES11.glGetTexParameteriv(target, pname, params, offset);
	}

	// C function void glGetTexParameteriv ( GLenum target, GLenum pname, GLint *params )

	public void glGetTexParameteriv(int target, int pname, java.nio.IntBuffer params) {
		GLES11.glGetTexParameteriv(target, pname, params);
	}

	// C function void glGetTexParameterxv ( GLenum target, GLenum pname, GLfixed *params )

	public void glGetTexParameterxv(int target, int pname, int[] params, int offset) {
		GLES11.glGetTexParameterxv(target, pname, params, offset);
	}

	// C function void glGetTexParameterxv ( GLenum target, GLenum pname, GLfixed *params )

	public void glGetTexParameterxv(int target, int pname, java.nio.IntBuffer params) {
		GLES11.glGetTexParameterxv(target, pname, params);
	}

	// C function GLboolean glIsBuffer ( GLuint buffer )

	public boolean glIsBuffer(int buffer) {
		return GLES11.glIsBuffer(buffer);
	}

	// C function GLboolean glIsEnabled ( GLenum cap )

	public boolean glIsEnabled(int cap) {
		return GLES11.glIsEnabled(cap);
	}

	// C function GLboolean glIsTexture ( GLuint texture )

	public boolean glIsTexture(int texture) {
		return GLES11.glIsTexture(texture);
	}

	// C function void glNormalPointer ( GLenum type, GLsizei stride, GLint offset )

	public void glNormalPointer(int type, int stride, int offset) {
		GLES11.glNormalPointer(type, stride, offset);
	}

	// C function void glPointParameterf ( GLenum pname, GLfloat param )

	public void glPointParameterf(int pname, float param) {
		GLES11.glPointParameterf(pname, param);
	}

	// C function void glPointParameterfv ( GLenum pname, const GLfloat *params )

	public void glPointParameterfv(int pname, float[] params, int offset) {
		GLES11.glPointParameterfv(pname, params, offset);
	}

	// C function void glPointParameterfv ( GLenum pname, const GLfloat *params )

	public void glPointParameterfv(int pname, java.nio.FloatBuffer params) {
		GLES11.glPointParameterfv(pname, params);
	}

	// C function void glPointParameterx ( GLenum pname, GLfixed param )

	public void glPointParameterx(int pname, int param) {
		GLES11.glPointParameterx(pname, param);
	}

	// C function void glPointParameterxv ( GLenum pname, const GLfixed *params )

	public void glPointParameterxv(int pname, int[] params, int offset) {
		GLES11.glPointParameterxv(pname, params, offset);
	}

	// C function void glPointParameterxv ( GLenum pname, const GLfixed *params )

	public void glPointParameterxv(int pname, java.nio.IntBuffer params) {
		GLES11.glPointParameterxv(pname, params);
	}

	// C function void glPointSizePointerOES ( GLenum type, GLsizei stride, const GLvoid *pointer )

	private void glPointSizePointerOESBounds(int type, int stride, java.nio.Buffer pointer, int remaining) {
		GLES11.glPointSizePointerOES(type, stride, pointer);
	}

	public void glPointSizePointerOES(
	    int type,
	    int stride,
	    java.nio.Buffer pointer) {
		glPointSizePointerOESBounds(
		    type,
		    stride,
		    pointer,
		    pointer.remaining());
		if (((type == GL_FLOAT)
		     || (type == GL_FIXED))
		    && (stride >= 0)) {
			_pointSizePointerOES = pointer;
		}
	}

	// C function void glTexCoordPointer ( GLint size, GLenum type, GLsizei stride, GLint offset )

	public void glTexCoordPointer(int size, int type, int stride, int offset) {
		GLES11.glTexCoordPointer(size, type, stride, offset);
	}

	// C function void glTexEnvi ( GLenum target, GLenum pname, GLint param )

	public void glTexEnvi(int target, int pname, int param) {
		GLES11.glTexEnvi(target, pname, param);
	}

	// C function void glTexEnviv ( GLenum target, GLenum pname, const GLint *params )

	public void glTexEnviv(int target, int pname, int[] params, int offset) {
		GLES11.glTexEnviv(target, pname, params, offset);
	}

	// C function void glTexEnviv ( GLenum target, GLenum pname, const GLint *params )

	public void glTexEnviv(int target, int pname, java.nio.IntBuffer params) {
		GLES11.glTexEnviv(target, pname, params);
	}

	// C function void glTexParameterfv ( GLenum target, GLenum pname, const GLfloat *params )

	public void glTexParameterfv(int target, int pname, float[] params, int offset) {
		GLES11.glTexParameterfv(target, pname, params, offset);
	}

	// C function void glTexParameterfv ( GLenum target, GLenum pname, const GLfloat *params )

	public void glTexParameterfv(int target, int pname, java.nio.FloatBuffer params) {
		GLES11.glTexParameterfv(target, pname, params);
	}

	// C function void glTexParameteri ( GLenum target, GLenum pname, GLint param )

	public void glTexParameteri(int target, int pname, int param) {
		GLES11.glTexParameteri(target, pname, param);
	}

	// C function void glTexParameteriv ( GLenum target, GLenum pname, const GLint *params )

	public void glTexParameteriv(int target, int pname, int[] params, int offset) {
		GLES11.glTexParameteriv(target, pname, params, offset);
	}

	// C function void glTexParameteriv ( GLenum target, GLenum pname, const GLint *params )

	public void glTexParameteriv(int target, int pname, java.nio.IntBuffer params) {
		GLES11.glTexParameteriv(target, pname, params);
	}

	// C function void glTexParameterxv ( GLenum target, GLenum pname, const GLfixed *params )

	public void glTexParameterxv(int target, int pname, int[] params, int offset) {
		GLES11.glTexParameterxv(target, pname, params, offset);
	}

	// C function void glTexParameterxv ( GLenum target, GLenum pname, const GLfixed *params )

	public void glTexParameterxv(int target, int pname, java.nio.IntBuffer params) {
		GLES11.glTexParameterxv(target, pname, params);
	}

	// C function void glVertexPointer ( GLint size, GLenum type, GLsizei stride, GLint offset )

	public void glVertexPointer(int size, int type, int stride, int offset) {
		GLES11.glVertexPointer(size, type, stride, offset);
	}

	// C function void glCurrentPaletteMatrixOES ( GLuint matrixpaletteindex )

	public void glCurrentPaletteMatrixOES(int matrixpaletteindex) {
		GLES11Ext.glCurrentPaletteMatrixOES(matrixpaletteindex);
	}

	// C function void glDrawTexfOES ( GLfloat x, GLfloat y, GLfloat z, GLfloat width, GLfloat height )

	public void glDrawTexfOES(float x, float y, float z, float width, float height) {
		GLES11Ext.glDrawTexfOES(x, y, z, width, height);
	}

	// C function void glDrawTexfvOES ( const GLfloat *coords )

	public void glDrawTexfvOES(float[] coords, int offset) {
		GLES11Ext.glDrawTexfvOES(coords, offset);
	}

	// C function void glDrawTexfvOES ( const GLfloat *coords )

	public void glDrawTexfvOES(java.nio.FloatBuffer coords) {
		GLES11Ext.glDrawTexfvOES(coords);
	}

	// C function void glDrawTexiOES ( GLint x, GLint y, GLint z, GLint width, GLint height )

	public void glDrawTexiOES(int x, int y, int z, int width, int height) {
		GLES11Ext.glDrawTexiOES(x, y, z, width, height);
	}

	// C function void glDrawTexivOES ( const GLint *coords )

	public void glDrawTexivOES(int[] coords, int offset) {
		GLES11Ext.glDrawTexivOES(coords, offset);
	}

	// C function void glDrawTexivOES ( const GLint *coords )

	public void glDrawTexivOES(java.nio.IntBuffer coords) {
		GLES11Ext.glDrawTexivOES(coords);
	}

	// C function void glDrawTexsOES ( GLshort x, GLshort y, GLshort z, GLshort width, GLshort height )

	public void glDrawTexsOES(short x, short y, short z, short width, short height) {
		GLES11Ext.glDrawTexsOES(x, y, z, width, height);
	}

	// C function void glDrawTexsvOES ( const GLshort *coords )

	public void glDrawTexsvOES(short[] coords, int offset) {
		GLES11Ext.glDrawTexsvOES(coords, offset);
	}

	// C function void glDrawTexsvOES ( const GLshort *coords )

	public void glDrawTexsvOES(java.nio.ShortBuffer coords) {
		GLES11Ext.glDrawTexsvOES(coords);
	}

	// C function void glDrawTexxOES ( GLfixed x, GLfixed y, GLfixed z, GLfixed width, GLfixed height )

	public void glDrawTexxOES(int x, int y, int z, int width, int height) {
		GLES11Ext.glDrawTexxOES(x, y, z, width, height);
	}

	// C function void glDrawTexxvOES ( const GLfixed *coords )

	public void glDrawTexxvOES(int[] coords, int offset) {
		GLES11Ext.glDrawTexxvOES(coords, offset);
	}

	// C function void glDrawTexxvOES ( const GLfixed *coords )

	public void glDrawTexxvOES(java.nio.IntBuffer coords) {
		GLES11Ext.glDrawTexxvOES(coords);
	}

	// C function void glLoadPaletteFromModelViewMatrixOES ( void )

	public void glLoadPaletteFromModelViewMatrixOES() {
		GLES11Ext.glLoadPaletteFromModelViewMatrixOES();
	}

	// C function void glMatrixIndexPointerOES ( GLint size, GLenum type, GLsizei stride, const GLvoid *pointer )

	private void glMatrixIndexPointerOESBounds(int size, int type, int stride, java.nio.Buffer pointer, int remaining) {
		GLES11Ext.glMatrixIndexPointerOES(size, type, stride, pointer);
	}

	public void glMatrixIndexPointerOES(
	    int size,
	    int type,
	    int stride,
	    java.nio.Buffer pointer) {
		glMatrixIndexPointerOESBounds(
		    size,
		    type,
		    stride,
		    pointer,
		    pointer.remaining());
		if (((size == 2)
		     || (size == 3)
		     || (size == 4))
		    && ((type == GL_FLOAT)
		        || (type == GL_BYTE)
		        || (type == GL_SHORT)
		        || (type == GL_FIXED))
		    && (stride >= 0)) {
			_matrixIndexPointerOES = pointer;
		}
	}

	// C function void glMatrixIndexPointerOES ( GLint size, GLenum type, GLsizei stride, GLint offset )

	public native void glMatrixIndexPointerOES(
	    int size,
	    int type,
	    int stride,
	    int offset);

	// C function void glWeightPointerOES ( GLint size, GLenum type, GLsizei stride, const GLvoid *pointer )

	private void glWeightPointerOESBounds(int size, int type, int stride, java.nio.Buffer pointer, int remaining) {
		GLES11Ext.glWeightPointerOES(size, type, stride, pointer);
	}

	public void glWeightPointerOES(
	    int size,
	    int type,
	    int stride,
	    java.nio.Buffer pointer) {
		glWeightPointerOESBounds(
		    size,
		    type,
		    stride,
		    pointer,
		    pointer.remaining());
	}

	// C function void glWeightPointerOES ( GLint size, GLenum type, GLsizei stride, GLint offset )

	public native void glWeightPointerOES(
	    int size,
	    int type,
	    int stride,
	    int offset);

	// C function void glBindFramebufferOES ( GLint target, GLint framebuffer )

	public void glBindFramebufferOES(int target, int framebuffer) {
		GLES11Ext.glBindFramebufferOES(target, framebuffer);
	}

	// C function void glBindRenderbufferOES ( GLint target, GLint renderbuffer )

	public void glBindRenderbufferOES(int target, int renderbuffer) {
		GLES11Ext.glBindRenderbufferOES(target, renderbuffer);
	}

	// C function void glBlendEquation ( GLint mode )

	public void glBlendEquation(int mode) {
		GLES11Ext.glBlendEquationOES(mode);
	}

	// C function void glBlendEquationSeparate ( GLint modeRGB, GLint modeAlpha )

	public void glBlendEquationSeparate(int modeRGB, int modeAlpha) {
		GLES11Ext.glBlendEquationSeparateOES(modeRGB, modeAlpha);
	}

	// C function void glBlendFuncSeparate ( GLint srcRGB, GLint dstRGB, GLint srcAlpha, GLint dstAlpha )

	public void glBlendFuncSeparate(int srcRGB, int dstRGB, int srcAlpha, int dstAlpha) {
		GLES11Ext.glBlendFuncSeparateOES(srcRGB, dstRGB, srcAlpha, dstAlpha);
	}

	// C function GLint glCheckFramebufferStatusOES ( GLint target )

	public int glCheckFramebufferStatusOES(int target) {
		return GLES11Ext.glCheckFramebufferStatusOES(target);
	}

	// C function void glDeleteFramebuffersOES ( GLint n, GLuint *framebuffers )

	public void glDeleteFramebuffersOES(int n, int[] framebuffers, int offset) {
		GLES11Ext.glDeleteFramebuffersOES(n, framebuffers, offset);
	}

	// C function void glDeleteFramebuffersOES ( GLint n, GLuint *framebuffers )

	public void glDeleteFramebuffersOES(int n, java.nio.IntBuffer framebuffers) {
		GLES11Ext.glDeleteFramebuffersOES(n, framebuffers);
	}

	// C function void glDeleteRenderbuffersOES ( GLint n, GLuint *renderbuffers )

	public void glDeleteRenderbuffersOES(int n, int[] renderbuffers, int offset) {
		GLES11Ext.glDeleteRenderbuffersOES(n, renderbuffers, offset);
	}

	// C function void glDeleteRenderbuffersOES ( GLint n, GLuint *renderbuffers )

	public void glDeleteRenderbuffersOES(int n, java.nio.IntBuffer renderbuffers) {
		GLES11Ext.glDeleteRenderbuffersOES(n, renderbuffers);
	}

	// C function void glFramebufferRenderbufferOES ( GLint target, GLint attachment, GLint renderbuffertarget, GLint renderbuffer )

	public void glFramebufferRenderbufferOES(int target, int attachment, int renderbuffertarget, int renderbuffer) {
		GLES11Ext.glFramebufferRenderbufferOES(target, attachment, renderbuffertarget, renderbuffer);
	}

	// C function void glFramebufferTexture2DOES ( GLint target, GLint attachment, GLint textarget, GLint texture, GLint level )

	public void glFramebufferTexture2DOES(int target, int attachment, int textarget, int texture, int level) {
		GLES11Ext.glFramebufferTexture2DOES(target, attachment, textarget, texture, level);
	}

	// C function void glGenerateMipmapOES ( GLint target )

	public void glGenerateMipmapOES(int target) {
		GLES11Ext.glGenerateMipmapOES(target);
	}

	// C function void glGenFramebuffersOES ( GLint n, GLuint *framebuffers )

	public void glGenFramebuffersOES(int n, int[] framebuffers, int offset) {
		GLES11Ext.glGenFramebuffersOES(n, framebuffers, offset);
	}

	// C function void glGenFramebuffersOES ( GLint n, GLuint *framebuffers )

	public void glGenFramebuffersOES(int n, java.nio.IntBuffer framebuffers) {
		GLES11Ext.glGenFramebuffersOES(n, framebuffers);
	}

	// C function void glGenRenderbuffersOES ( GLint n, GLuint *renderbuffers )

	public void glGenRenderbuffersOES(int n, int[] renderbuffers, int offset) {
		GLES11Ext.glGenRenderbuffersOES(n, renderbuffers, offset);
	}

	// C function void glGenRenderbuffersOES ( GLint n, GLuint *renderbuffers )

	public void glGenRenderbuffersOES(int n, java.nio.IntBuffer renderbuffers) {
		GLES11Ext.glGenRenderbuffersOES(n, renderbuffers);
	}

	// C function void glGetFramebufferAttachmentParameterivOES ( GLint target, GLint attachment, GLint pname, GLint *params )

	public void glGetFramebufferAttachmentParameterivOES(int target, int attachment, int pname, int[] params, int offset) {
		GLES11Ext.glGetFramebufferAttachmentParameterivOES(target, attachment, pname, params, offset);
	}

	// C function void glGetFramebufferAttachmentParameterivOES ( GLint target, GLint attachment, GLint pname, GLint *params )

	public void glGetFramebufferAttachmentParameterivOES(int target, int attachment, int pname, java.nio.IntBuffer params) {
		GLES11Ext.glGetFramebufferAttachmentParameterivOES(target, attachment, pname, params);
	}

	// C function void glGetRenderbufferParameterivOES ( GLint target, GLint pname, GLint *params )

	public void glGetRenderbufferParameterivOES(int target, int pname, int[] params, int offset) {
		GLES11Ext.glGetRenderbufferParameterivOES(target, pname, params, offset);
	}

	// C function void glGetRenderbufferParameterivOES ( GLint target, GLint pname, GLint *params )

	public void glGetRenderbufferParameterivOES(int target, int pname, java.nio.IntBuffer params) {
		GLES11Ext.glGetRenderbufferParameterivOES(target, pname, params);
	}

	// C function void glGetTexGenfv ( GLint coord, GLint pname, GLfloat *params )

	public void glGetTexGenfv(int coord, int pname, float[] params, int offset) {
		GLES11Ext.glGetTexGenfvOES(coord, pname, params, offset);
	}

	// C function void glGetTexGenfv ( GLint coord, GLint pname, GLfloat *params )

	public void glGetTexGenfv(int coord, int pname, java.nio.FloatBuffer params) {
		GLES11Ext.glGetTexGenfvOES(coord, pname, params);
	}

	// C function void glGetTexGeniv ( GLint coord, GLint pname, GLint *params )

	public void glGetTexGeniv(int coord, int pname, int[] params, int offset) {
		GLES11Ext.glGetTexGenivOES(coord, pname, params, offset);
	}

	// C function void glGetTexGeniv ( GLint coord, GLint pname, GLint *params )

	public void glGetTexGeniv(int coord, int pname, java.nio.IntBuffer params) {
		GLES11Ext.glGetTexGenivOES(coord, pname, params);
	}

	// C function void glGetTexGenxv ( GLint coord, GLint pname, GLint *params )

	public void glGetTexGenxv(int coord, int pname, int[] params, int offset) {
		GLES11Ext.glGetTexGenxvOES(coord, pname, params, offset);
	}

	// C function void glGetTexGenxv ( GLint coord, GLint pname, GLint *params )

	public void glGetTexGenxv(int coord, int pname, java.nio.IntBuffer params) {
		GLES11Ext.glGetTexGenxvOES(coord, pname, params);
	}

	// C function GLboolean glIsFramebufferOES ( GLint framebuffer )

	public boolean glIsFramebufferOES(int framebuffer) {
		return GLES11Ext.glIsFramebufferOES(framebuffer);
	}

	// C function GLboolean glIsRenderbufferOES ( GLint renderbuffer )

	public boolean glIsRenderbufferOES(int renderbuffer) {
		return GLES11Ext.glIsRenderbufferOES(renderbuffer);
	}

	// C function void glRenderbufferStorageOES ( GLint target, GLint internalformat, GLint width, GLint height )

	public void glRenderbufferStorageOES(int target, int internalformat, int width, int height) {
		GLES11Ext.glRenderbufferStorageOES(target, internalformat, width, height);
	}

	// C function void glTexGenf ( GLint coord, GLint pname, GLfloat param )

	public void glTexGenf(int coord, int pname, float param) {
		GLES11Ext.glTexGenfOES(coord, pname, param);
	}

	// C function void glTexGenfv ( GLint coord, GLint pname, GLfloat *params )

	public void glTexGenfv(int coord, int pname, float[] params, int offset) {
		GLES11Ext.glTexGenfvOES(coord, pname, params, offset);
	}

	// C function void glTexGenfv ( GLint coord, GLint pname, GLfloat *params )

	public void glTexGenfv(int coord, int pname, java.nio.FloatBuffer params) {
		GLES11Ext.glTexGenfvOES(coord, pname, params);
	}

	// C function void glTexGeni ( GLint coord, GLint pname, GLint param )

	public void glTexGeni(int coord, int pname, int param) {
		GLES11Ext.glTexGeniOES(coord, pname, param);
	}

	// C function void glTexGeniv ( GLint coord, GLint pname, GLint *params )

	public void glTexGeniv(int coord, int pname, int[] params, int offset) {
		GLES11Ext.glTexGenivOES(coord, pname, params, offset);
	}

	// C function void glTexGeniv ( GLint coord, GLint pname, GLint *params )

	public void glTexGeniv(int coord, int pname, java.nio.IntBuffer params) {
		GLES11Ext.glTexGenivOES(coord, pname, params);
	}

	// C function void glTexGenx ( GLint coord, GLint pname, GLint param )

	public void glTexGenx(int coord, int pname, int param) {
		GLES11Ext.glTexGenxOES(coord, pname, param);
	}

	// C function void glTexGenxv ( GLint coord, GLint pname, GLint *params )

	public void glTexGenxv(int coord, int pname, int[] params, int offset) {
		GLES11Ext.glTexGenxvOES(coord, pname, params, offset);
	}

	// C function void glTexGenxv ( GLint coord, GLint pname, GLint *params )

	public void glTexGenxv(int coord, int pname, java.nio.IntBuffer params) {
		GLES11Ext.glTexGenxvOES(coord, pname, params);
	}
}
