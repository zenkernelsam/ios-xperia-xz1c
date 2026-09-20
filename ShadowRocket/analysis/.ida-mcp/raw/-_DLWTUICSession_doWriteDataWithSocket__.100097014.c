// -[DLWTUICSession doWriteDataWithSocket:] @ 0x100097014 size=0x10c
void __cdecl -[DLWTUICSession doWriteDataWithSocket:](DLWTUICSession *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  DLWTUICWritePacket *currentWrite; // x22
  unsigned int v7; // w0
  unsigned int flags; // w9
  DLWServer *v9; // x21
  unsigned int v10; // w22

  v4 = objc_retain(a3);
  v5 = v4;
  if ( self->conn )
  {
    currentWrite = self->currentWrite;
    v7 = (unsigned int)objc_msgSend(v4, "canAcceptBytes");
    if ( currentWrite )
    {
      if ( (v7 & 1) != 0 )
      {
        flags = self->flags;
        if ( (flags & 0x200) != 0 )
        {
          self->flags = flags & 0xFFFFFDFF;
          -[DLWTUICSession updateAdjustTimer](self, "updateAdjustTimer");
        }
        -[DLWTUICSession setHeartbeats:](self, "setHeartbeats:", 0);
        if ( -[DLWTUICSession version](self, "version")
          && self->currentWrite->datagram
          && (v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server")),
              v10 = -[DLWServer udp](v9, "udp"),
              objc_release(v9),
              v10 != 2) )
        {
          -[DLWTUICSession doWriteUniDataWithSocket:](self, "doWriteUniDataWithSocket:", v5);
        }
        else
        {
          -[DLWTUICSession doWriteBidiDataWithSocket:](self, "doWriteBidiDataWithSocket:", v5);
        }
      }
      else
      {
        objc_msgSend(v5, "resumeWriteSource");
      }
    }
    else if ( v7 )
    {
      objc_msgSend(v5, "suspendWriteSource");
    }
  }
  objc_release(v5);
}