// -[DLWV2raySession continueRead] @ 0x100141a14 size=0x11c
void __cdecl -[DLWV2raySession continueRead](DLWV2raySession *self, SEL a2)
{
  id v3; // x20
  unsigned __int8 v4; // w20
  id v5; // x0
  void *v6; // x21
  void *v7; // x0
  void *v8; // x20
  DLWChainSocket *v9; // x19

  if ( !-[DLWV2raySession reading](self, "reading") && !-[DLWMuxSession readsPaused](self, "readsPaused") )
  {
    -[DLWV2raySession setReading:](self, "setReading:", 1);
    if ( !-[DLWMuxSession handshaked](self, "handshaked") )
      goto LABEL_11;
    v3 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
    objc_release(v3);
    if ( !v3 )
      goto LABEL_11;
    v4 = -[DLWV2raySession websocket](self, "websocket");
    v5 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
    v6 = v5;
    v7 = (v4 & 1) != 0 ? objc_msgSend(v5, "websocketNextReadLength") : objc_msgSend(v5, "backendNextReadLength");
    v8 = v7;
    objc_release(v6);
    if ( v8 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](self, "socket"));
      -[DLWChainSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:](
        v9,
        "readDataToLength:withTimeout:buffer:bufferOffset:tag:",
        v8,
        0,
        0,
        0,
        -1.0);
    }
    else
    {
LABEL_11:
      v9 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](self, "socket"));
      -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
        v9,
        "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
        0,
        0,
        4096,
        0,
        -1.0);
    }
    objc_release(v9);
  }
}