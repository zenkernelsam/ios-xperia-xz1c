// -[DLWStreamRelaySocket readRemoteData] @ 0x1000fb8bc
void __cdecl -[DLWStreamRelaySocket readRemoteData](DLWStreamRelaySocket *self, SEL a2)
{
  DLWChainSocket *v3; // x20
  DLWBackend *v4; // x20
  char v5; // w21
  DLWBackend *v6; // x21
  void *v7; // x20
  DLWChainSocket *v8; // x19

  if ( !-[DLWStreamRelaySocket reading](self, "reading") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
    objc_release(v3);
    if ( v3 )
    {
      -[DLWStreamRelaySocket setReading:](self, "setReading:", 1);
      v4 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
      v5 = objc_opt_respondsToSelector(v4, "backendNextReadLength");
      objc_release(v4);
      if ( (v5 & 1) != 0
        && (v6 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend")),
            v7 = -[DLWBackend backendNextReadLength](v6, "backendNextReadLength"),
            objc_release(v6),
            v7) )
      {
        v8 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
        -[DLWChainSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:](
          v8,
          "readDataToLength:withTimeout:buffer:bufferOffset:tag:",
          v7,
          0,
          0,
          1,
          -1.0);
      }
      else
      {
        v8 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
        -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
          v8,
          "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
          0,
          0,
          4096,
          1,
          -1.0);
      }
      objc_release(v8);
    }
  }
}
