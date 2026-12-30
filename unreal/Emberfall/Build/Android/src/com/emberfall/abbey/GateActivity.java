// The first thing the icon opens: a telephone without a renderer for the game gets a sentence instead of a crash. The rule is the one of Emberfall_UPL.xml.
package com.emberfall.abbey;

import android.app.Activity;
import android.app.ActivityManager;
import android.app.AlertDialog;
import android.content.Context;
import android.content.Intent;
import android.os.Build;
import android.os.Bundle;

public class GateActivity extends Activity
{
	private static final int VULKAN_1_1 = 0x00401000, GLES_3_2 = 0x00030002;

	private boolean canDraw()
	{
		if (Build.VERSION.SDK_INT >= 29 && getPackageManager().hasSystemFeature("android.hardware.vulkan.version", VULKAN_1_1)) return true;
		ActivityManager m = (ActivityManager) getSystemService(Context.ACTIVITY_SERVICE);
		return m.getDeviceConfigurationInfo().reqGlEsVersion >= GLES_3_2;
	}

	@Override
	protected void onCreate(Bundle state)
	{
		super.onCreate(state);
		// the icon was touched while the game runs: back to the game
		if (!isTaskRoot() && getIntent().hasCategory(Intent.CATEGORY_LAUNCHER)) { finish(); return; }
		if (!canDraw())
		{
			new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
				.setTitle("이 기기에서는 실행할 수 없습니다")
				.setMessage("잿불 수도원을 실행하려면 Vulkan 1.1(안드로이드 10 이상) 또는 OpenGL ES 3.2를 지원하는 기기가 필요합니다.")
				.setPositiveButton("닫기", (d, w) -> finish())
				.setOnCancelListener(d -> finish())
				.show();
			return;
		}
		Intent go = new Intent().setClassName(this, "com.epicgames.unreal.SplashActivity").addFlags(Intent.FLAG_ACTIVITY_NO_ANIMATION);
		if (getIntent().getExtras() != null) go.putExtras(getIntent().getExtras());
		startActivity(go);
		finish();
		overridePendingTransition(0, 0);
	}
}
