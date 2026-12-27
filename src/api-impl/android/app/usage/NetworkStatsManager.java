package android.app.usage;

import android.net.ConnectivityManager;
import android.os.Handler;

/* AOSP NetworkStatsManager (modules/Connectivity framework-t). ATL has no INetworkStatsService: the
 * summary is empty and usage callbacks are accepted without being reported. */
public class NetworkStatsManager {
	public static abstract class UsageCallback {
		public abstract void onThresholdReached(int networkType, String subscriberId);
	}

	/* AOSP querySummary(): createTemplate() accepts TYPE_MOBILE and TYPE_WIFI and throws
	 * IllegalArgumentException otherwise, which querySummary() turns into null; a valid type
	 * yields a NetworkStats from the service, here one without entries */
	public NetworkStats querySummary(int networkType, String subscriberId, long startTime, long endTime)
	    throws SecurityException, android.os.RemoteException {
		if (networkType != ConnectivityManager.TYPE_MOBILE && networkType != ConnectivityManager.TYPE_WIFI) {
			return null;
		}
		return new NetworkStats();
	}

	public void registerUsageCallback(int networkType, String subscriberId, long thresholdBytes,
	                                  UsageCallback callback) {
	}

	public void registerUsageCallback(int networkType, String subscriberId, long thresholdBytes,
	                                  UsageCallback callback, Handler handler) {
	}

	public void unregisterUsageCallback(UsageCallback callback) {
	}
}
