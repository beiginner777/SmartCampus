package com.example.smartcampus.ui.common

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.PorterDuff
import android.graphics.PorterDuffXfermode

/** 解析头像 drawable id：icon 优先，找不到回落 jerry，仍找不到返回 0 */
fun resolveAvatarDrawableId(context: Context, iconName: String): Int {
    if (iconName.isNotBlank()) {
        val base = iconName.substringBeforeLast('.')
        val id = context.resources.getIdentifier(base, "drawable", context.packageName)
        if (id != 0) return id
    }
    return context.resources.getIdentifier("jerry", "drawable", context.packageName)
}

/** 圆形头像 Bitmap：加载 icon（找不到用 jerry 兜底），仍没有则用昵称生成 */
fun loadAvatarBitmap(context: Context, iconName: String, nickname: String, sizePx: Int): Bitmap {
    val id = resolveAvatarDrawableId(context, iconName)
    val src = if (id != 0) BitmapFactory.decodeResource(context.resources, id) else null
    return if (src != null) circleBitmap(src, sizePx) else generatedAvatarBitmap(nickname, sizePx)
}

/** 缩放并裁剪成圆形 */
private fun circleBitmap(src: Bitmap, size: Int): Bitmap {
    val scaled = Bitmap.createScaledBitmap(src, size, size, true)
    val out = Bitmap.createBitmap(size, size, Bitmap.Config.ARGB_8888)
    val canvas = Canvas(out)
    val paint = Paint(Paint.ANTI_ALIAS_FLAG)
    canvas.drawCircle(size / 2f, size / 2f, size / 2f, paint)
    paint.xfermode = PorterDuffXfermode(PorterDuff.Mode.SRC_IN)
    canvas.drawBitmap(scaled, 0f, 0f, paint)
    return out
}

/** 用昵称生成圆形头像（背景色取哈希，中央首字符） */
private fun generatedAvatarBitmap(nickname: String, sizePx: Int): Bitmap {
    val bmp = Bitmap.createBitmap(sizePx, sizePx, Bitmap.Config.ARGB_8888)
    val canvas = Canvas(bmp)
    val paint = Paint(Paint.ANTI_ALIAS_FLAG)
    paint.color = (nickname.hashCode() and 0xFFFFFF) or -0x1000000
    canvas.drawCircle(sizePx / 2f, sizePx / 2f, sizePx / 2f, paint)
    val initial = if (nickname.isNotEmpty()) nickname.substring(0, 1) else "?"
    paint.color = android.graphics.Color.WHITE
    paint.textSize = sizePx * 0.5f
    paint.textAlign = Paint.Align.CENTER
    val fm = paint.fontMetrics
    val baseline = sizePx / 2f - (fm.ascent + fm.descent) / 2f
    canvas.drawText(initial, sizePx / 2f, baseline, paint)
    return bmp
}
