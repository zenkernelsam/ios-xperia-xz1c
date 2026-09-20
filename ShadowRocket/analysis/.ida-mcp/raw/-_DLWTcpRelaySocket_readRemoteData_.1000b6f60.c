// -[DLWTcpRelaySocket readRemoteData] @ 0x1000b6f60
void __cdecl -[DLWTcpRelaySocket readRemoteData](DLWTcpRelaySocket *self, SEL a2)
{
  DLWBackend *v3; // x20
  char v4; // w21
  DLWBackend *v5; // x21
  void *v6; // x20
  DLWChainSocket *v7; // x19
  DLWChainSocket *v8; // x19

  if ( !-[DLWTcpRelaySocket reading](self, "reading") )
  {
    -[DLWTcpRelaySocket setReading:](self, "setReading:", 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
    v4 = objc_opt_respondsToSelector(v3, "backendNextReadLength");
    objc_release(v3);
    if ( (v4 & 1) != 0
      && (v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend")),
          v6 = -[DLWBackend backendNextReadLength](v5, "backendNextReadLength"),
          objc_release(v5),
          v6) )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
      -[DLWChainSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:](
        v7,
        "readDataToLength:withTimeout:buffer:bufferOffset:tag:",
        v6,
        0,
        0,
        1,
        -1.0);
      objc_release(v7);
    }
    else
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
      -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
        v8,
        "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
        0,
        0,
        4096,
        1,
        -1.0);
      objc_release(v8);
    }
  }
}
