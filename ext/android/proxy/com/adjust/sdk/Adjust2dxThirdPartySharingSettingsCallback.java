package com.adjust.sdk;

public class Adjust2dxThirdPartySharingSettingsCallback implements OnThirdPartySharingSettingsReadListener {
	public native void thirdPartySharingSettingsReadWithId(String thirdPartySharingSettingsJson, long callbackId);

	private long callbackId = 0;

	public Adjust2dxThirdPartySharingSettingsCallback(long callbackId) {
		this.callbackId = callbackId;
	}

	@Override
	public void onThirdPartySharingSettingsRead(AdjustThirdPartySharingResult thirdPartySharingResult) {
		thirdPartySharingSettingsReadWithId(thirdPartySharingResult != null ? thirdPartySharingResult.getThirdPartySharingSettingsJson() : null, callbackId);
	}
}
