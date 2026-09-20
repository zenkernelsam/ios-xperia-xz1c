// -[DLWHTTP2UpstreamBase writeData:] @ 0x100081120
void __cdecl -[DLWHTTP2UpstreamBase writeData:](DLWHTTP2UpstreamBase *self, SEL a2, id a3)
{
  DLWChainSocket *v4; // x19
  DLWBackend *v5; // x20
  DLWBackend *v6; // x22
  DLWChainSocket *v7; // x20
  DLWChainSocket *v8; // x0
  double v9; // d0
  DLWChainSocket *v10; // x2

  v4 = (DLWChainSocket *)objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
  objc_release(v5);
  if ( !v5 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
    v7 = v8;
    v9 = -1.0;
    v10 = v4;
    goto LABEL_5;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendWriteData:](v6, "backendWriteData:", v4));
  objc_release(v4);
  objc_release(v6);
  if ( -[DLWChainSocket length](v7, "length") )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
    v4 = v8;
    v9 = -1.0;
    v10 = v7;
LABEL_5:
    -[DLWChainSocket writeData:withTimeout:tag:](v8, "writeData:withTimeout:tag:", v10, 0, v9);
    objc_release(v4);
  }
  objc_release(v7);
}
