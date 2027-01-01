package android.atl;

import android.annotation.Nullable;
import android.app.AlarmManager;
import android.app.Service;
import android.app.job.JobScheduler;
import android.content.pm.PackageParser;
import android.os.Handler;
import android.os.Looper;
import android.util.DisplayMetrics;
import android.util.Log;
import android.util.Slog;
import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;

public final class ATLLoadedAppManager {
	private static final String TAG = "ATLLoadedAppManager";
	private static final HashMap<String, ATLLoadedApp> loaded_apps = new HashMap<>();
	private static final HashMap<String, PackageParser.Package> loaded_packages = new HashMap<>();
	private static final Object load_lock = new Object();
	private static final HashSet<String> always_visible_packages = new HashSet<>();
	private static final HashSet<String> always_allow_query_all_packages = new HashSet<>();

	static {
		// Always allow MicroG to be visible for application compatibility.
		always_visible_packages.addAll(ATLLoadedApp.play_services);
		// Always allow MicroG to see all applications for compatibility.
		always_allow_query_all_packages.addAll(ATLLoadedApp.play_services);
	}

	private ATLLoadedAppManager() {}

	/* adds a dir with bionic-linked libraries of a package loaded into the process to the linker's path */
	private static native void native_addLibrarySearchPath(String dir);

	/* the package without parsing an APK: the primary, the framework, a loaded app or a package already parsed for
	 * a package manager query; null if it has not been loaded or parsed yet */
	@Nullable
	public static PackageParser.Package peekPackageFromPackageName(String packageName) {
		ATLLoadedApp app = ATLLoadedApp.getPrimaryApplication();
		if (app.pkg.packageName.equals(packageName)) {
			return app.pkg;
		}
		if ("android".equals(packageName) || "atl".equals(packageName)) {
			return ATLLoadedApp.getSystemApplication().pkg;
		}
		synchronized (load_lock) {
			app = loaded_apps.get(packageName);
			if (app != null) {
				return app.pkg;
			}
			return loaded_packages.get(packageName);
		}
	}

	@Nullable
	public static PackageParser.Package getPackageFromPackageName(String packageName) {
		PackageParser.Package pkg = peekPackageFromPackageName(packageName);
		if (pkg != null) {
			return pkg;
		}
		return loadPackage(packageName);
	}

	@Nullable
	public static ATLLoadedApp peekAppFromPackageName(String packageName) {
		ATLLoadedApp app = ATLLoadedApp.getPrimaryApplication();
		if (app.pkg.packageName.equals(packageName)) {
			return app;
		}
		if ("android".equals(packageName) || "atl".equals(packageName)) {
			return ATLLoadedApp.getSystemApplication();
		}
		return loaded_apps.get(packageName);
	}

	/* The packages whose code shares this process: the primary app and every package loaded into it (Play
	 * Services and their modules). ActivityManager's RunningAppProcessInfo.pkgList lists them like the packages
	 * of a shared uid on AOSP, so Binder callers are not mistaken for the primary app alone. */
	/* The class loader a Bundle/Parcel uses when the caller passes none (AOSP framework loader): ATL's
	 * framework loader only sees api-impl.jar, so Parcelables of the app (JobScheduler bundles, etc.)
	 * need the primary application's loader, or one of the other packages loaded into this process. */
	private static ClassLoader default_class_loader;
	private static ClassLoader default_class_loader_base;

	public static synchronized ClassLoader getDefaultClassLoader(ClassLoader fallback) {
		ATLLoadedApp primary = ATLLoadedApp.getLoadedPrimaryApplication();
		if (primary == null || primary.class_loader == null)
			return fallback;
		if (default_class_loader == null || default_class_loader_base != fallback) {
			default_class_loader_base = fallback;
			default_class_loader = new ClassLoader(fallback) {
				@Override
				protected Class<?> findClass(String name) throws ClassNotFoundException {
					ATLLoadedApp app = ATLLoadedApp.getLoadedPrimaryApplication();
					if (app != null && app.class_loader != null) {
						try {
							return app.class_loader.loadClass(name);
						} catch (ClassNotFoundException ignored) {
						}
					}
					synchronized (load_lock) {
						for (ATLLoadedApp loaded : loaded_apps.values()) {
							if (loaded.class_loader == null || (app != null && loaded.class_loader == app.class_loader))
								continue;
							try {
								return loaded.class_loader.loadClass(name);
							} catch (ClassNotFoundException ignored) {
							}
						}
					}
					throw new ClassNotFoundException(name);
				}
			};
		}
		return default_class_loader;
	}

	public static String[] getPackagesInProcess() {
		ArrayList<String> packages = new ArrayList<>();
		packages.add(ATLLoadedApp.getPrimaryApplication().pkg.packageName);
		synchronized (load_lock) {
			for (String packageName : loaded_apps.keySet()) {
				if (!packages.contains(packageName))
					packages.add(packageName);
			}
			for (String packageName : loaded_packages.keySet()) {
				if (!packages.contains(packageName))
					packages.add(packageName);
			}
		}
		return packages.toArray(new String[0]);
	}

	/* the primary app and every package loaded into this process; a snapshot so that the callers do not hold
	 * load_lock while they ask the apps (which take their own service locks, and apps can be loaded meanwhile) */
	private static ArrayList<ATLLoadedApp> appsInProcess() {
		ArrayList<ATLLoadedApp> apps = new ArrayList<>();
		ATLLoadedApp primary = ATLLoadedApp.getLoadedPrimaryApplication();
		if (primary != null)
			apps.add(primary);
		synchronized (load_lock) {
			for (ATLLoadedApp app : loaded_apps.values())
				if (app != primary)
					apps.add(app);
		}
		return apps;
	}

	public static boolean hasRunningServicesInProcess() {
		for (ATLLoadedApp app : appsInProcess())
			if (app.hasRunningServices())
				return true;
		return false;
	}

	public static boolean hasPendingServiceWorkInProcess() {
		for (ATLLoadedApp app : appsInProcess())
			if (app.hasPendingServiceWork())
				return true;
		return false;
	}

	public static boolean hasBackgroundWorkInProcess() {
		if (ATLLoadedApp.getLoadedPrimaryApplication() == null)
			return false;
		return hasRunningServicesInProcess() || hasPendingServiceWorkInProcess()
		    || JobScheduler.hasPendingJobs() || AlarmManager.hasPendingAlarms();
	}

	/* tells the native window whether the app still has work to finish after its window is closed, so that it
	 * keeps the process (and hides the window instead of exiting) while there is some */
	public static void updateBackgroundWork() {
		if (ATLLoadedApp.getLoadedPrimaryApplication() == null)
			return; // not in an app (e.g. a host test): no native window to tell
		boolean hasWork = hasBackgroundWorkInProcess();
		Service.nativeSetBackgroundWork(hasWork);
		/* in a process of its own (android:process), no components left means the process ends (ATLProcess):
		 * check once more on its main looper once background work (e.g. a job or alarm) may have ended */
		if (!hasWork && ATLProcess.isSecondary())
			new Handler(Looper.getMainLooper()).post(new Runnable() {
				@Override
				public void run() {
					ATLProcess.onServicesGone();
				}
			});
	}

	@Nullable
	public static ATLLoadedApp getAppFromPackageName(String packageName) {
		ATLLoadedApp app = peekAppFromPackageName(packageName);
		if (app != null) {
			return app;
		}
		return loadApplication(packageName);
	}

	private static PackageParser.Package loadPackage(String packageName) {
		if (!isPackageVisible(ATLLoadedApp.getPrimaryApplication().pkg.packageName, packageName)) {
			// No right to view this package.
			return null;
		}
		PackageParser.Package pkg;
		synchronized (load_lock) {
			ATLLoadedApp app = loaded_apps.get(packageName);
			if (app != null) {
				return app.pkg;
			}
			pkg = loaded_packages.get(packageName);
			if (pkg != null) {
				return pkg;
			}
			File installed_apk_location = new File(ATLPaths.installed_apks_dir, packageName + ".apk");
			if (!installed_apk_location.isFile()) {
				return null;
			}
			PackageParser packageParser = new PackageParser(installed_apk_location.getPath());
			pkg = packageParser.parsePackage(installed_apk_location,
			                                 installed_apk_location.getPath(), new DisplayMetrics(), 0);
			if (pkg != null) {
				setInstalledPaths(pkg);
				packageParser.collectCertificates(pkg, 0);
				if (ATLLoadedApp.play_services.contains(packageName)) {
					ATLSigHelper.addGMSSignatures(pkg);
				}
				loaded_packages.put(packageName, pkg);
			} else {
				Slog.e(TAG, "Failed to load package " + packageName);
			}
		}
		return pkg;
	}

	private static ATLLoadedApp loadApplication(String packageName) {
		if (!isPackageVisible(ATLLoadedApp.getPrimaryApplication().pkg.packageName, packageName)) {
			// No right to view this package.
			return null;
		}
		ATLLoadedApp app;
		synchronized (load_lock) {
			app = loaded_apps.get(packageName);
			if (app != null) {
				return app;
			}
			if (Log.isLoggable(TAG, Log.DEBUG))
				Slog.d(TAG, "Attempting to load " + packageName + " into " + ATLLoadedApp.getPrimaryApplication().pkg.packageName);
			File installed_apk_location = new File(ATLPaths.installed_apks_dir, packageName + ".apk");
			File installed_lib_location = new File(getDataDir(packageName), "lib");
			if (!installed_apk_location.isFile()) {
				return null;
			}
			String apk_path = installed_apk_location.getPath();
			String lib_path = installed_lib_location.isDirectory() ? installed_lib_location.getPath() : null;
			/* if a package manager query already parsed the manifest (and collected its certificates), load the
			 * application from that Package instead of parsing and certifying the APK again */
			PackageParser.Package cachedPkg = loaded_packages.get(packageName);
			try {
				app = ATLLoadedApp.loadFromPath(apk_path, lib_path, apk_path, cachedPkg);
				setInstalledPaths(app.pkg);
				app.pkg.applicationInfo.nativeLibraryDir = lib_path;
				/* like the linker namespace AOSP creates for the class loader (LoadedApk), so that
				 * System.loadLibrary() from the package's code can load its libraries */
				if (lib_path != null)
					native_addLibrarySearchPath(lib_path);
				/* LoadedApk.makePaths(): and the libraries stored uncompressed in the APK */
				if (app.pkg.applicationInfo.primaryCpuAbi != null)
					native_addLibrarySearchPath(apk_path + "!/lib/" + app.pkg.applicationInfo.primaryCpuAbi);
				if (Log.isLoggable(TAG, Log.DEBUG))
					Slog.d(TAG, "loadApplication(\"" + packageName + "\")");
				loaded_packages.put(packageName, app.pkg);
				loaded_apps.put(packageName, app);
			} catch (IOException e) {
				if (cachedPkg != null) {
					// loadFromPath may have added split fields/components before failing
					loaded_packages.remove(packageName);
				}
				Slog.e(TAG, "Failed to load " + packageName, e);
				return null;
			}
		}
		return app;
	}

	/**
	 * The data directory of an installed package: the one main.c gives the package when it is
	 * started from its file in _installed_apks_, so the package keeps its data whether it runs as
	 * the app or is loaded into another app's process.
	 */
	public static File getDataDir(String packageName) {
		return new File(ATLPaths.app_data_dir_base, packageName + ".apk_");
	}

	public static boolean isInstalled(String packageName) {
		return new File(ATLPaths.installed_apks_dir, packageName + ".apk").isFile();
	}

	/**
	 * Start an activity of another installed package, as Android starts it in that package's own
	 * process: ATL hands the package to the program in ATL_LAUNCH_COMMAND (an app starter), or
	 * starts its file in _installed_apks_ with android-translation-layer. False when the package is
	 * the caller's own, runs in the app's process (Play Services) or is not installed.
	 */
	public static boolean startInstalledApp(String callerPackageName, String packageName) {
		return startInstalledApp(callerPackageName, packageName, null);
	}

	/* uri: a link for the app, as from its menu entry (--uri) */
	public static boolean startInstalledApp(String callerPackageName, String packageName, String uri) {
		if (packageName == null || packageName.equals(callerPackageName) ||
		    always_visible_packages.contains(packageName) || !isInstalled(packageName))
			return false;
		List<String> command = new ArrayList<>();
		String launchCommand = System.getenv("ATL_LAUNCH_COMMAND");
		if (launchCommand != null && !launchCommand.trim().isEmpty()) {
			command.addAll(Arrays.asList(launchCommand.trim().split("\\s+")));
			if (uri != null)
				command.addAll(Arrays.asList("--uri", uri));
			command.add(packageName);
		} else {
			command.addAll(Arrays.asList("/usr/bin/env", "android-translation-layer",
			                             new File(ATLPaths.installed_apks_dir, packageName + ".apk").getPath()));
			if (uri != null)
				command.add("--uri=" + uri);
		}
		Slog.i(TAG, "starting installed app " + packageName + ": " + command);
		try {
			new ProcessBuilder(command).inheritIO().start();
			return true;
		} catch (IOException e) {
			Slog.e(TAG, "cannot start " + packageName, e);
			return false;
		}
	}

	private static void setInstalledPaths(PackageParser.Package pkg) {
		File apk = new File(ATLPaths.installed_apks_dir, pkg.packageName + ".apk");
		pkg.applicationInfo.sourceDir = apk.getPath();
		pkg.applicationInfo.publicSourceDir = apk.getPath();
		pkg.applicationInfo.dataDir = getDataDir(pkg.packageName).getPath();
		pkg.applicationInfo.deviceProtectedDataDir = pkg.applicationInfo.dataDir;
		pkg.applicationInfo.nativeLibraryDir = new File(getDataDir(pkg.packageName), "lib").getPath();
	}

	/**
	 * The packages the app sees, as AOSP's getInstalledPackages() with package visibility: the app
	 * itself and the packages in _installed_apks_ that it may see.
	 */
	public static List<String> getInstalledPackageNames() {
		String primaryPackageName = ATLLoadedApp.getPrimaryApplication().pkg.packageName;
		List<String> names = new ArrayList<>();
		names.add(primaryPackageName);
		String[] files = ATLPaths.installed_apks_dir.list();
		if (files != null) {
			Arrays.sort(files);
			for (String file : files) {
				if (!file.endsWith(".apk"))
					continue;
				String packageName = file.substring(0, file.length() - ".apk".length());
				if (!packageName.equals(primaryPackageName) && isPackageVisible(primaryPackageName, packageName))
					names.add(packageName);
			}
		}
		return names;
	}

	/**
	 * The package that installed `packageName` (AOSP InstallSource.mInstallerPackageName): the starter keeps it as
	 * "installer" in the PACKAGE.json next to the APK when an app store installed the app through ATL's
	 * PackageInstaller (ATL_INSTALLER_PACKAGE of ATL_INSTALL_COMMAND); null if it did not record one.
	 */
	public static String recordedInstaller(String packageName) {
		File meta = new File(ATLPaths.installed_apks_dir, packageName + ".json");
		if (!meta.isFile())
			return null;
		try {
			org.json.JSONObject json = new org.json.JSONObject(new String(java.nio.file.Files.readAllBytes(meta.toPath()),
			                                                              java.nio.charset.StandardCharsets.UTF_8));
			String installer = json.optString("installer", "");
			return installer.isEmpty() ? null : installer;
		} catch (IOException | org.json.JSONException e) {
			Slog.w(TAG, "cannot read " + meta + ": " + e);
			return null;
		}
	}

	/**
	 * The other installed apps that take `type` shared (SEND/SEND_MULTIPLE), for the share sheet, which is system UI
	 * and sees every app: {package, label, icon file}. The starter keeps the types each app takes in "share_types"
	 * of the PACKAGE.json next to its APK (from the app's filters in CATEGORY_DEFAULT); apps installed before it
	 * did lack them and are not offered.
	 */
	public static List<String[]> shareTargets(String type, String ownPackageName) {
		List<String[]> targets = new ArrayList<>();
		String[] files = ATLPaths.installed_apks_dir.list();
		if (files == null || type == null)
			return targets;
		Arrays.sort(files);
		String wanted = type.toLowerCase(java.util.Locale.ROOT);
		for (String file : files) {
			if (!file.endsWith(".json"))
				continue;
			String packageName = file.substring(0, file.length() - ".json".length());
			if (packageName.equals(ownPackageName) || always_visible_packages.contains(packageName)
			    || !new File(ATLPaths.installed_apks_dir, packageName + ".apk").isFile())
				continue;
			try {
				org.json.JSONObject meta = new org.json.JSONObject(new String(java.nio.file.Files.readAllBytes(
				    new File(ATLPaths.installed_apks_dir, file).toPath()), java.nio.charset.StandardCharsets.UTF_8));
				org.json.JSONArray types = meta.optJSONArray("share_types");
				if (types == null)
					continue;
				for (int i = 0; i < types.length(); i++) {
					if (mimeMatches(types.getString(i).toLowerCase(java.util.Locale.ROOT), wanted)) {
						File icon = new File(ATLPaths.installed_apks_dir, packageName + ".png");
						targets.add(new String[] {packageName, meta.optString("label", packageName),
						                          icon.isFile() ? icon.getPath() : null});
						break;
					}
				}
			} catch (IOException | org.json.JSONException e) {
				Slog.w(TAG, "shareTargets: cannot read " + file + ": " + e);
			}
		}
		return targets;
	}

	/* a filter's type against what is shared, both possibly with a * subtype (as Intent.normalizeMimeType/IntentFilter) */
	private static boolean mimeMatches(String filter, String type) {
		if (filter.equals("*/*") || filter.equals("*") || filter.equals(type))
			return true;
		int f = filter.indexOf('/'), t = type.indexOf('/');
		if (f < 0 || t < 0)
			return false;
		String fMain = filter.substring(0, f), tMain = type.substring(0, t);
		return fMain.equals(tMain) && (filter.endsWith("/*") || type.endsWith("/*"));
	}

	/**
	 * Find an exported content provider of another package, as AOSP's provider lookup over all
	 * packages; ATL looks only at the packages every app may see (Play Services), the provider
	 * then runs in the app's process like the rest of the package.
	 */
	@Nullable
	public static PackageParser.Provider findForeignProvider(String authority) {
		String primaryPackageName = ATLLoadedApp.getPrimaryApplication().pkg.packageName;
		/* look in packages already parsed or loaded first, without parsing any APK */
		for (String packageName : always_visible_packages) {
			if (packageName.equals(primaryPackageName)) {
				continue;
			}
			PackageParser.Package pkg = peekPackageFromPackageName(packageName);
			if (pkg == null) {
				continue;
			}
			PackageParser.Provider provider = findProviderByAuthority(pkg, authority);
			if (provider != null) {
				return provider;
			}
		}
		/* then parse installed packages not parsed yet, until one has the provider */
		for (String packageName : always_visible_packages) {
			if (packageName.equals(primaryPackageName) || peekPackageFromPackageName(packageName) != null
			    || !isInstalled(packageName)) {
				continue;
			}
			PackageParser.Package pkg = getPackageFromPackageName(packageName);
			if (pkg == null) {
				continue;
			}
			PackageParser.Provider provider = findProviderByAuthority(pkg, authority);
			if (provider != null) {
				return provider;
			}
		}
		return null;
	}

	@Nullable
	private static PackageParser.Provider findProviderByAuthority(PackageParser.Package pkg, String authority) {
		for (PackageParser.Provider provider : pkg.providers) {
			if (provider.info.exported && authority.equals(provider.info.authority)) {
				return provider;
			}
		}
		return null;
	}

	/* AOSP AppsFilterImpl.shouldFilterApplication(): an app holding QUERY_ALL_PACKAGES, or one that targets
	 * SDK 29 or lower, sees every package (the <queries> element is not looked at yet) */
	private static boolean isPackageVisible(String sourcePackageName, String targetPackageName) {
		if (always_visible_packages.contains(targetPackageName) || always_allow_query_all_packages.contains(sourcePackageName))
			return true;
		ATLLoadedApp primary = ATLLoadedApp.getPrimaryApplication();
		if (!primary.pkg.packageName.equals(sourcePackageName))
			return false;
		return primary.pkg.applicationInfo.targetSdkVersion <= 29
		    || primary.pkg.requestedPermissions.contains("android.permission.QUERY_ALL_PACKAGES");
	}
}
