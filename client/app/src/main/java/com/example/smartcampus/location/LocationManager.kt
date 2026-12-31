package com.example.smartcampus.location

import android.content.Context
import android.util.Log
import com.amap.api.location.AMapLocation
import com.amap.api.location.AMapLocationClient
import com.amap.api.location.AMapLocationClientOption
import com.amap.api.location.AMapLocationListener
import com.amap.api.maps.model.LatLng
import kotlinx.coroutines.flow.MutableSharedFlow
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.SharedFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asSharedFlow
import kotlinx.coroutines.flow.asStateFlow

/** 一次定位结果：坐标 + 精度（米） */
data class LocationPoint(
    val latLng: LatLng,
    val accuracy: Float,
)

/**
 * 定位管理（M2 接入）：包装高德 [AMapLocationClient]，持续定位并暴露坐标与精度。
 *
 * 职责：权限申请（由 Activity 完成）→ 持续定位 → 通过 [locations] 抛出 [LocationPoint]，
 * 上层（MapViewModel）据此周期上报到服务端 AOI、并展示定位误差。
 */
class LocationManager(private val context: Context) {

    private val _locations = MutableSharedFlow<LocationPoint>(extraBufferCapacity = 16)
    val locations: SharedFlow<LocationPoint> = _locations.asSharedFlow()

    /** 最近一次定位结果（供 broadcast 页拉附近历史等场景读取，无需重复订阅定位流） */
    private val _lastLocation = MutableStateFlow<LocationPoint?>(null)
    val lastLocation: StateFlow<LocationPoint?> = _lastLocation.asStateFlow()

    private var client: AMapLocationClient? = null

    private val listener = AMapLocationListener { location ->
        if (location == null) return@AMapLocationListener
        if (location.errorCode != AMapLocation.LOCATION_SUCCESS) {
            Log.w(TAG, "定位失败 errorCode=${location.errorCode} ${location.errorInfo}")
            return@AMapLocationListener
        }
        // 用 Log.w（华为/荣耀默认过滤 Log.d/Log.i）
        Log.w(TAG, "定位成功 lat=${location.latitude} lng=${location.longitude} accuracy=${location.accuracy}m type=${location.locationType}")
        val point = LocationPoint(LatLng(location.latitude, location.longitude), location.accuracy)
        _lastLocation.value = point
        _locations.tryEmit(point)
    }

    fun start() {
        if (client != null) return
        val c = AMapLocationClient(context.applicationContext)
        c.setLocationOption(
            AMapLocationClientOption().apply {
                locationMode = AMapLocationClientOption.AMapLocationMode.Hight_Accuracy
                interval = 3_000  // 3s 一次，与服务端坐标上报节流一致
                isOnceLocation = false
            }
        )
        c.setLocationListener(listener)
        c.startLocation()
        client = c
    }

    fun stop() {
        client?.stopLocation()
        client?.onDestroy()
        client = null
    }

    companion object {
        private const val TAG = "LocationManager"
    }
}
