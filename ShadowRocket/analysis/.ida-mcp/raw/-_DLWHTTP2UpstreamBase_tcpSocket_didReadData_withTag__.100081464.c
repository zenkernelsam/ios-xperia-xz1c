// -[DLWHTTP2UpstreamBase tcpSocket:didReadData:withTag:] @ 0x100081464 size=0x1d0
void __cdecl -[DLWHTTP2UpstreamBase tcpSocket:didReadData:withTag:](
        DLWHTTP2UpstreamBase *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v6; // x19
  DLWBackend *v7; // x21
  DLWBackend *v8; // x22
  void *v9; // x21
  DLWChainSocket *v10; // x22
  unsigned __int8 v11; // w23
  DLWBackend *v12; // x22
  DLWBackend *v13; // x22
  unsigned int v14; // w23
  DLWBackend *v15; // x22
  id v16; // x23
  __int64 v17; // [xsp+8h] [xbp-38h] BYREF

  v6 = objc_retain(a4);
  -[DLWHTTP2UpstreamBase setIsReading:](self, "setIsReading:", 0);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
  objc_release(v7);
  if ( v7 )
  {
    v17 = 0;
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendReadData:state:](v8, "backendReadData:state:", v6, &v17));
    objc_release(v8);
    if ( (v17 & 4) != 0 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
      v14 = (unsigned int)-[DLWBackend backendHandshake](v13, "backendHandshake");
      objc_release(v13);
      if ( v14 )
      {
        v15 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWBackend ALPN](v15, "ALPN"));
        -[DLWHTTP2UpstreamBase didNegotiateProtocolWithALPN:](self, "didNegotiateProtocolWithALPN:", v16);
        objc_release(v16);
        objc_release(v15);
      }
      else
      {
        -[DLWHTTP2UpstreamBase startReading](self, "startReading");
      }
    }
    else
    {
      if ( (v17 & 2) == 0 )
        goto LABEL_21;
      if ( (v17 & 0x10) == 0 )
      {
        v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
        v11 = -[DLWChainSocket supportsMux](v10, "supportsMux");
        objc_release(v10);
        if ( (v11 & 1) == 0 )
        {
          v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
          -[DLWBackend fallback](v12, "fallback");
          objc_release(v12);
        }
      }
      if ( objc_msgSend(v9, "length") )
      {
LABEL_21:
        if ( objc_msgSend(v9, "length") )
          -[DLWHTTP2UpstreamBase processData:](self, "processData:", v9);
        objc_release(v9);
        goto LABEL_12;
      }
      -[DLWHTTP2UpstreamBase disconnect](self, "disconnect");
    }
    objc_release(v9);
    goto LABEL_18;
  }
  -[DLWHTTP2UpstreamBase processData:](self, "processData:", v6);
LABEL_12:
  -[DLWHTTP2UpstreamBase startReading](self, "startReading");
LABEL_18:
  objc_release(v6);
}