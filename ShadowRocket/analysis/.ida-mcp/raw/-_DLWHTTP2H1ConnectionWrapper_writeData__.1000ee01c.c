// -[DLWHTTP2H1ConnectionWrapper writeData:] @ 0x1000ee01c
void __cdecl -[DLWHTTP2H1ConnectionWrapper writeData:](DLWHTTP2H1ConnectionWrapper *self, SEL a2, id a3)
{
  id v4; // x19
  DLWBackend *v5; // x21
  DLWBackend *v6; // x21
  void *v7; // x22
  DLWChainSocket *v8; // x21

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
    objc_release(v5);
    if ( !v5
      || (v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend")),
          v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendWriteData:](v6, "backendWriteData:", v4)),
          objc_release(v4),
          objc_release(v6),
          v4 = v7,
          objc_msgSend(v7, "length")) )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
      -[DLWChainSocket writeData:withTimeout:tag:](
        v8,
        "writeData:withTimeout:tag:",
        v4,
        -[DLWHTTP2H1ConnectionWrapper streamId](self, "streamId"),
        -1.0);
      objc_release(v8);
    }
  }
  objc_release(v4);
}
