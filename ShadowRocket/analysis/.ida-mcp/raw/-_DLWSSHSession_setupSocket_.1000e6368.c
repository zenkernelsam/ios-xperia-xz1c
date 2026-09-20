// -[DLWSSHSession setupSocket] @ 0x1000e6368 size=0xec
void __cdecl -[DLWSSHSession setupSocket](DLWSSHSession *self, SEL a2)
{
  __int64 stateIndex; // x20
  id v4; // x21
  void *v5; // x22

  self->flags &= 0xFFFFFF9B;
  -[DLWMuxSession setConnected:](self, "setConnected:", 0);
  -[DLWSSHSession setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  ++self->stateIndex;
  -[DLWSSHSession stopConnectTimer](self, "stopConnectTimer");
  -[DLWSSHSession unsetReadWriteEvent](self, "unsetReadWriteEvent");
  if ( -[DLWSSHSession createSocket](self, "createSocket") )
  {
    stateIndex = (unsigned int)self->stateIndex;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession address](self, "address"));
    v5 = objc_msgSend(v4, "copy");
    objc_release(v4);
    -[DLWSSHSession startConnectTimer](self, "startConnectTimer");
    -[DLWSSHSession connectSocket:address:stateIndex:](
      self,
      "connectSocket:address:stateIndex:",
      (unsigned int)self->socketFD,
      v5,
      stateIndex);
    objc_release(v5);
  }
  else
  {
    -[DLWSSHSession closeWithReason:](self, "closeWithReason:", CFSTR("connect error"));
  }
}