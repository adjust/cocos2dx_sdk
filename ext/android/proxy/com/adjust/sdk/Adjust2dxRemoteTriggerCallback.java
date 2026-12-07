package com.adjust.sdk;

public class Adjust2dxRemoteTriggerCallback implements OnRemoteTriggerListener {
	public native void remoteTriggerReceived(String label, String payload);

	public Adjust2dxRemoteTriggerCallback() {}

	@Override
	public void onRemoteTrigger(AdjustRemoteTrigger remoteTrigger) {
		if (remoteTrigger == null) {
			return;
		}
		String payload = remoteTrigger.getPayload() != null ? remoteTrigger.getPayload().toString() : "{}";
		remoteTriggerReceived(remoteTrigger.getLabel(), payload);
	}
}
