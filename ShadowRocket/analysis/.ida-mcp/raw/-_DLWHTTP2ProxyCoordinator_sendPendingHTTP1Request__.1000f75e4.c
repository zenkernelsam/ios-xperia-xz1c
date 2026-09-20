// -[DLWHTTP2ProxyCoordinator sendPendingHTTP1Request:] @ 0x1000f75e4
void __cdecl -[DLWHTTP2ProxyCoordinator sendPendingHTTP1Request:](DLWHTTP2ProxyCoordinator *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x21
  void *v6; // x22
  DLWHTTP2UpstreamConnection *v7; // x19

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "toFrame"));
  v6 = objc_msgSend(v4, "remoteStreamId");
  objc_release(v4);
  objc_msgSend(v5, "setStreamId:", v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator upstreamConnection](self, "upstreamConnection"));
  -[DLWHTTP2UpstreamConnection writeFrame:](v7, "writeFrame:", v5);
  objc_release(v7);
  objc_release(v5);
}
