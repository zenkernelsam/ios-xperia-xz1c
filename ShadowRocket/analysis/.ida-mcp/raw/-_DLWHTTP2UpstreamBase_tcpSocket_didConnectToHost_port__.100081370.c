// -[DLWHTTP2UpstreamBase tcpSocket:didConnectToHost:port:] @ 0x100081370 size=0xf4
void __cdecl -[DLWHTTP2UpstreamBase tcpSocket:didConnectToHost:port:](
        DLWHTTP2UpstreamBase *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  id v6; // x19
  DLWBackend *v7; // x21
  DLWBackend *v8; // x21
  unsigned __int8 v9; // w22
  DLWBackend *v10; // x21
  id v11; // x22

  v6 = objc_retain(a3);
  -[DLWHTTP2UpstreamBase setIsReading:](self, "setIsReading:", 0);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
    v9 = (unsigned __int8)-[DLWBackend backendHandshake](v8, "backendHandshake");
    objc_release(v8);
    if ( (v9 & 1) == 0 )
    {
      -[DLWHTTP2UpstreamBase startReading](self, "startReading");
      goto LABEL_7;
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend ALPN](v10, "ALPN"));
    -[DLWHTTP2UpstreamBase didNegotiateProtocolWithALPN:](self, "didNegotiateProtocolWithALPN:", v11);
    objc_release(v11);
  }
  else
  {
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "ALPN"));
    -[DLWHTTP2UpstreamBase didNegotiateProtocolWithALPN:](self, "didNegotiateProtocolWithALPN:", v10);
  }
  objc_release(v10);
LABEL_7:
  objc_release(v6);
}