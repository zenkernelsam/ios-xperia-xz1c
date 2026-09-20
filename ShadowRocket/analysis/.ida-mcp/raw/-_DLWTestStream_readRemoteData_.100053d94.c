// -[DLWTestStream readRemoteData] @ 0x100053d94
void __cdecl -[DLWTestStream readRemoteData](DLWTestStream *self, SEL a2)
{
  DLWBackend *v3; // x0
  DLWBackend *v4; // x20
  DLWBackend *v5; // x22
  void *v6; // x21
  DLWChainSocket *v7; // x20
  DLWChainSocket *v8; // x20

  if ( !-[DLWTestStream reading](self, "reading") )
  {
    -[DLWTestStream setReading:](self, "setReading:", 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    if ( v3
      && (v4 = v3,
          v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend")),
          v6 = -[DLWBackend backendNextReadLength](v5, "backendNextReadLength"),
          objc_release(v5),
          objc_release(v4),
          v6) )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      -[DLWTestStream timeout](self, "timeout");
      -[DLWChainSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:](
        v7,
        "readDataToLength:withTimeout:buffer:bufferOffset:tag:",
        v6,
        0,
        0,
        1);
      objc_release(v7);
    }
    else
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      -[DLWTestStream timeout](self, "timeout");
      -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
        v8,
        "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
        0,
        0,
        4096,
        1);
      objc_release(v8);
    }
  }
}
