package org.amnezia.vpn

import android.content.Context
import android.net.ConnectivityManager
import android.net.InetAddresses
import android.net.Network
import android.net.NetworkCapabilities
import android.net.VpnService
import android.os.Build
import android.os.Process
import java.io.IOException
import java.net.Inet4Address
import java.net.InetSocketAddress
import javax.net.ssl.SSLSocket
import javax.net.ssl.SSLSocketFactory
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

internal val Context.recoveryFlag
    get() = noBackupFilesDir.resolve("auto-recovery-enabled")

internal class RecoveryPolicy {
    private var failures = 0
    private var attempts = 0

    val intervalMillis: Long
        get() = if (failures == 0) 60_000L else 15_000L shl failures

    fun record(success: Boolean): Boolean {
        failures = if (success) 0 else minOf(3, failures + 1)
        if (failures < 3 || attempts >= 2) return false
        failures = 0
        attempts++
        return true
    }
}

internal class TunnelHealth(
    private val service: VpnService,
    private val report: (Int) -> Unit,
    private val reconnect: () -> Unit
) {
    private var job: Job? = null
    private var policy = RecoveryPolicy()

    fun reset() {
        stop()
        policy = RecoveryPolicy()
    }

    fun stop() {
        job?.cancel()
        job = null
    }

    fun start(scope: CoroutineScope) {
        stop()
        job = scope.launch {
            var lastResult: Int? = null
            while (true) {
                delay(policy.intervalMillis)
                if (!service.recoveryFlag.exists()) return@launch
                val network = tunnel()
                val healthy = network != null && withContext(Dispatchers.IO) {
                    probe(network, "1.1.1.1") || probe(network, "8.8.8.8")
                }
                if (!service.recoveryFlag.exists()) return@launch
                if (network == null || network != tunnel()) {
                    policy.record(true)
                    if (lastResult != UNAVAILABLE) report(UNAVAILABLE)
                    lastResult = UNAVAILABLE
                    continue
                }
                val result = if (healthy) HEALTHY else FAILED
                if (lastResult != result) report(result)
                lastResult = result
                if (policy.record(healthy)) {
                    report(RECOVERING)
                    reconnect()
                    return@launch
                }
            }
        }
    }

    private fun tunnel(): Network? {
        if (Build.VERSION.SDK_INT < 30 || !service.isLockdownEnabled) return null
        val manager = service.getSystemService(ConnectivityManager::class.java) ?: return null
        val active = manager.activeNetwork ?: return null
        val caps = manager.getNetworkCapabilities(active) ?: return null
        if (!caps.hasTransport(NetworkCapabilities.TRANSPORT_VPN) || caps.ownerUid != Process.myUid()) return null
        val links = manager.getLinkProperties(active) ?: return null
        return active.takeIf { links.routes.any { it.isDefaultRoute && it.destination.address is Inet4Address } }
    }

    private fun probe(network: Network, host: String): Boolean {
        return try {
            network.socketFactory.createSocket().use { socket ->
                socket.soTimeout = 5000
                socket.connect(InetSocketAddress(InetAddresses.parseNumericAddress(host), 443), 5000)
                val factory = SSLSocketFactory.getDefault() as SSLSocketFactory
                (factory.createSocket(socket, host, 443, true) as SSLSocket).use { tls ->
                    tls.soTimeout = 5000
                    tls.sslParameters = tls.sslParameters.apply { endpointIdentificationAlgorithm = "HTTPS" }
                    tls.startHandshake()
                }
            }
            true
        } catch (_: IOException) {
            false
        } catch (_: SecurityException) {
            false
        }
    }

    private companion object {
        const val UNAVAILABLE = 0
        const val HEALTHY = 1
        const val FAILED = 2
        const val RECOVERING = 3
    }
}
