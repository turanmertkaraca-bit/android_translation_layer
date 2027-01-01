package com.android.internal.os;

import android.atl.annotation.Export;
import android.atl.crypto.OpenSSLProvider;
import android.os.SystemProperties;
import java.security.Security;
import java.util.TimeZone;
import org.apache.harmony.luni.internal.util.TimezoneGetter;

/**
 * Main entry point for runtime initialization.  Not for
 * public consumption.
 * @hide
 */
public class RuntimeInit {
	/* the part of AOSP's commonInit() that applies here; called from main() before any app code */
	@Export
	protected static final void commonInit() {
		/*
		 * CloseGuard warnings are full Java stack traces from finalizers of resources that were not explicitly
		 * closed. ATL's framework glue triggers them on ordinary resource use (ParcelFileDescriptor while reading
		 * WebP/media), which is large log spam on the tablet; off unless ATL_CLOSEGUARD=1/true asks for them.
		 */
		String closeGuard = System.getenv("ATL_CLOSEGUARD");
		if (!"1".equals(closeGuard) && !"true".equals(closeGuard))
			dalvik.system.CloseGuard.setEnabled(false);

		/*
		 * Install a TimezoneGetter subclass for ZoneInfo.db
		 */
		TimezoneGetter.setInstance(new TimezoneGetter() {
			@Override
			public String getId() {
				return SystemProperties.get("persist.sys.timezone");
			}
		});
		TimeZone.setDefault(null);

		/*
		 * Crypto in native code first, as Conscrypt's OpenSSLProvider is the first provider on Android
		 */
		Security.insertProviderAt(new OpenSSLProvider(), 1);
	}
}
