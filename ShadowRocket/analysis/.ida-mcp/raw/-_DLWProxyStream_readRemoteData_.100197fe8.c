// -[DLWProxyStream readRemoteData] @ 0x100197fe8
void __cdecl -[DLWProxyStream readRemoteData](DLWProxyStream *self, SEL a2)
{
  DLWBackend *v3; // x0
  DLWBackend *v4; // x21
  DLWBackend *v5; // x22
  void *v6; // x20
  DLWChainSocket *v7; // x19
  __int64 v8; // x20
  DLWChainSocket *v9; // x19

  if ( (-[DLWBaseStream flags](self, "flags") & 0xC000000) == 0 )
  {
    if ( -[DLWProxyStream pendingLocalWrite](self, "pendingLocalWrite") <= 0x10000 )
    {
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x4000000);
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
        -[DLWChainSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:](
          v7,
          "readDataToLength:withTimeout:buffer:bufferOffset:tag:",
          v6,
          0,
          0,
          -6,
          -1.0);
        objc_release(v7);
      }
      else
      {
        if ( ((unsigned __int8)-[DLWProxyStream features](self, "features") & 2) != 0 )
          v8 = 4096;
        else
          v8 = 2048;
        v9 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
        -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
          v9,
          "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
          0,
          0,
          v8,
          -6,
          -1.0);
        objc_release(v9);
      }
    }
    else
    {
      -[DLWProxyStream setRemoteReadBackpressured:](self, "setRemoteReadBackpressured:", 1);
    }
  }
}
