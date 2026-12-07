package com.adjust.sdk;

public class Adjust2dxThirdPartySharingSettingsChangedCallback implements OnThirdPartySharingSettingsChangedListener {
	public native void thirdPartySharingSettingsChanged(String thirdPartySharingSettingsJson);

	public Adjust2dxThirdPartySharingSettingsChangedCallback() {}

	@Override
	public void onThirdPartySharingSettingsChanged(AdjustThirdPartySharingResult thirdPartySharingResult) {
		thirdPartySharingSettingsChanged(thirdPartySharingResult != null ? thirdPartySharingResult.getThirdPartySharingSettingsJson() : null);
	}
}
