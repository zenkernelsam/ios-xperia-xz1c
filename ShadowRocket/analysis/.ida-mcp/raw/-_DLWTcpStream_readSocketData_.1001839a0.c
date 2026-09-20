// -[DLWTcpStream readSocketData] @ 0x1001839a0
void __cdecl -[DLWTcpStream readSocketData](DLWTcpStream *self, SEL a2)
{
  DLWBackend *v3; // x0
  DLWBackend *v4; // x20
  DLWBackend *v5; // x22
  void *v6; // x21
  DLWChainSocket *v7; // x20

  if ( (-[DLWBaseStream flags](self, "flags") & 0x8400000) == 0
    && -[DLWTcpStream pcb](self, "pcb")
    && *((_WORD *)-[DLWTcpStream pcb](self, "pcb") + 78) )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x8000000);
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
        2,
        -1.0);
    }
    else
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
        v7,
        "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
        0,
        0,
        -[DLWTcpStream maxReadLength](self, "maxReadLength"),
        0,
        -1.0);
    }
    objc_release(v7);
  }
}
