// -[DLWTunnelControlDispatcher handleTailscaleRequest:packet:] @ 0x1001de110 size=0xf8
void __cdecl -[DLWTunnelControlDispatcher handleTailscaleRequest:packet:](
        DLWTunnelControlDispatcher *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x22
  id v7; // x19
  id v8; // x21
  void *v9; // x23
  void *v10; // x24
  DLWTailscaleTunnel *v11; // x23
  id v12; // x24

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(
         +[DLWTunnelControlMessage payloadFromMessage:](
           &OBJC_CLASS___DLWTunnelControlMessage,
           "payloadFromMessage:",
           v7));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("refreshRTT")));
  v10 = objc_msgSend(v9, "boolValue");
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel tailscaleStatusSnapshotRefreshingRTT:](v11, "tailscaleStatusSnapshotRefreshingRTT:", v10));
  objc_release(v11);
  -[DLWTunnelControlDispatcher writeResponsePayload:error:request:packet:](
    self,
    "writeResponsePayload:error:request:packet:",
    v12,
    0,
    v7,
    v6);
  objc_release(v6);
  objc_release(v7);
  objc_release(v12);
  objc_release(v8);
}