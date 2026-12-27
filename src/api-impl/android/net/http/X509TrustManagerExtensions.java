package android.net.http;

import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;
import java.security.GeneralSecurityException;
import java.security.cert.CertificateException;
import java.security.cert.X509Certificate;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Arrays;
import java.util.List;
import javax.net.ssl.X509TrustManager;

public class X509TrustManagerExtensions {

	private final X509TrustManager mTrustManager;

	public X509TrustManagerExtensions(X509TrustManager tm) {
		if (tm == null) {
			throw new IllegalArgumentException("TrustManager must not be null");
		}
		mTrustManager = tm;
	}

	public List<X509Certificate> checkServerTrusted(X509Certificate[] chain,
	                                                String authType, String host) throws CertificateException {
		mTrustManager.checkServerTrusted(chain, authType);
		List<X509Certificate> result = new ArrayList<X509Certificate>(Arrays.asList(chain));
		if (chain.length > 0) {
			X509Certificate last = chain[chain.length - 1];
			if (!last.getSubjectX500Principal().equals(last.getIssuerX500Principal())) {
				X509Certificate[] accepted = mTrustManager.getAcceptedIssuers();
				if (accepted != null) {
					for (X509Certificate issuer : accepted) {
						if (issuer == null || issuer.equals(last)
						    || !issuer.getSubjectX500Principal().equals(last.getIssuerX500Principal())) {
							continue;
						}
						try {
							last.verify(issuer.getPublicKey());
						} catch (GeneralSecurityException e) {
							continue;
						}
						result.add(issuer);
						break;
					}
				}
			}
		}
		return Collections.unmodifiableList(result);
	}

	/* AOSP X509TrustManagerExtensions.checkServerTrusted(chain, ocspData, tlsSctData, authType, host), duck-typed
	 * branch: ATL has no TrustManagerImpl, the trust manager must offer the same method itself */
	public List<X509Certificate> checkServerTrusted(X509Certificate[] chain, byte[] ocspData, byte[] tlsSctData,
	                                                String authType, String host) throws CertificateException {
		Method m;
		try {
			m = mTrustManager.getClass().getMethod("checkServerTrusted", X509Certificate[].class, byte[].class,
			                                       byte[].class, String.class, String.class);
		} catch (NoSuchMethodException e) {
			throw new IllegalArgumentException("Required method"
			                                   + " checkServerTrusted(X509Certificate[], byte[], byte[], String, String)"
			                                   + " missing");
		}
		try {
			@SuppressWarnings("unchecked")
			List<X509Certificate> result =
			    (List<X509Certificate>) m.invoke(mTrustManager, chain, ocspData, tlsSctData, authType, host);
			return result == null ? Collections.<X509Certificate>emptyList() : result;
		} catch (IllegalAccessException e) {
			throw new CertificateException("Failed to call checkServerTrusted", e);
		} catch (InvocationTargetException e) {
			if (e.getCause() instanceof CertificateException) {
				throw (CertificateException) e.getCause();
			}
			if (e.getCause() instanceof RuntimeException) {
				throw (RuntimeException) e.getCause();
			}
			throw new CertificateException("checkServerTrusted failed", e.getCause());
		}
	}
    /* AOSP 16 API; no backing hardware/service in ATL */
    public boolean isSameTrustConfiguration(String arg0, String arg1) { return false; }
    /* AOSP 16 API; no backing hardware/service in ATL */
    public boolean isUserAddedCertificate(java.security.cert.X509Certificate arg0) { return false; }
}
