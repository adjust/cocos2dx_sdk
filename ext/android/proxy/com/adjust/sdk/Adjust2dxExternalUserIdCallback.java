package com.adjust.sdk;

public class Adjust2dxExternalUserIdCallback implements OnExternalUserIdReadListener {
	public native void externalUserIdReadWithId(String externalUserId, long callbackId);

	private long callbackId = 0;

	public Adjust2dxExternalUserIdCallback(long callbackId) {
		this.callbackId = callbackId;
	}

	@Override
	public void onExternalUserIdRead(String externalUserId) {
		externalUserIdReadWithId(externalUserId, callbackId);
	}
}
