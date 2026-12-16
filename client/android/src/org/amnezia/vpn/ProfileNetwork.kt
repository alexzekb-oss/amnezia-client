package org.amnezia.vpn

import android.Manifest
import android.annotation.SuppressLint
import android.app.Activity
import android.content.Intent
import android.content.pm.PackageManager
import android.location.LocationManager
import android.net.ConnectivityManager
import android.net.Network
import android.net.NetworkCapabilities
import android.net.NetworkRequest
import android.net.Uri
import android.net.wifi.WifiInfo
import android.net.wifi.WifiManager
import android.os.Build
import android.provider.Settings
import java.util.concurrent.ConcurrentHashMap

internal class ProfileNetwork(private val activity: Activity) {
    private val manager = activity.getSystemService(ConnectivityManager::class.java)
    private val names = ConcurrentHashMap<Network, String>()
    private var callback: ConnectivityManager.NetworkCallback? = null
    @Volatile private var requested = false

    private fun permitted() =
        activity.checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) == PackageManager.PERMISSION_GRANTED

    private fun locationOn() = activity.getSystemService(LocationManager::class.java)?.isLocationEnabled == true

    fun requestAccess() {
        when {
            !permitted() && !requested -> {
                requested = true
                activity.requestPermissions(arrayOf(Manifest.permission.ACCESS_COARSE_LOCATION, Manifest.permission.ACCESS_FINE_LOCATION), 8074)
            }
            !permitted() -> activity.startActivity(
                Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:${activity.packageName}"))
            )
            !locationOn() -> activity.startActivity(Intent(Settings.ACTION_LOCATION_SOURCE_SETTINGS))
            else -> activity.startActivity(Intent(Settings.ACTION_WIFI_SETTINGS))
        }
    }

    @Synchronized
    fun stop() {
        val listener = callback ?: return
        callback = null
        names.clear()
        runCatching { manager?.unregisterNetworkCallback(listener) }
    }

    private fun name(info: WifiInfo?): String? {
        val ssid = info?.ssid?.removeSurrounding("\"")
        return ssid?.takeUnless { it.isBlank() || it == WifiManager.UNKNOWN_SSID }
    }

    @Synchronized
    private fun listen(connectivity: ConnectivityManager) {
        if (Build.VERSION.SDK_INT < 31 || callback != null) return
        val listener = object : ConnectivityManager.NetworkCallback(ConnectivityManager.NetworkCallback.FLAG_INCLUDE_LOCATION_INFO) {
            override fun onCapabilitiesChanged(network: Network, caps: NetworkCapabilities) {
                synchronized(this@ProfileNetwork) {
                    if (callback !== this) return
                    val ssid = name(caps.transportInfo as? WifiInfo)
                    if (ssid == null) names.remove(network) else names[network] = ssid
                }
            }

            override fun onLost(network: Network) {
                names.remove(network)
            }
        }
        val request = NetworkRequest.Builder().addTransportType(NetworkCapabilities.TRANSPORT_WIFI).build()
        runCatching { connectivity.registerNetworkCallback(request, listener) }.onSuccess { callback = listener }
    }

    @Suppress("DEPRECATION")
    @SuppressLint("MissingPermission")
    fun read(): String {
        val connectivity = manager ?: return "offline|"
        val active = connectivity.activeNetwork ?: return "offline|"
        val top = connectivity.getNetworkCapabilities(active) ?: return "offline|"
        val vpn = top.hasTransport(NetworkCapabilities.TRANSPORT_VPN)
        val network = if (vpn) {
            val viaWifi = top.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)
            val viaMobile = top.hasTransport(NetworkCapabilities.TRANSPORT_CELLULAR)
            val candidates = connectivity.allNetworks.filter { other ->
                val caps = connectivity.getNetworkCapabilities(other) ?: return@filter false
                val wifi = caps.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)
                val mobile = caps.hasTransport(NetworkCapabilities.TRANSPORT_CELLULAR)
                caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_NOT_VPN) &&
                    caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_VALIDATED) && wifi != mobile &&
                    (viaWifi == viaMobile || wifi == viaWifi)
            }
            candidates.singleOrNull() ?: return "ambiguous|"
        } else active
        val caps = connectivity.getNetworkCapabilities(network) ?: return "offline|"
        val wifi = caps.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)
        val mobile = caps.hasTransport(NetworkCapabilities.TRANSPORT_CELLULAR)
        if (wifi == mobile) return "ambiguous|"
        if (!caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_VALIDATED)) return "unvalidated|"
        if (mobile) {
            stop()
            return "mobile|mobile"
        }
        if (!permitted()) {
            stop()
            return if (requested) "denied|wifi" else "permission|wifi"
        }
        if (!locationOn()) {
            stop()
            return "location|wifi"
        }
        listen(connectivity)
        val ssid = names[network] ?: name(caps.transportInfo as? WifiInfo) ?: runCatching {
            name(activity.applicationContext.getSystemService(WifiManager::class.java)?.connectionInfo)
        }.getOrNull()
        return if (ssid == null) "hidden|wifi" else "known|wifi:$ssid"
    }
}
