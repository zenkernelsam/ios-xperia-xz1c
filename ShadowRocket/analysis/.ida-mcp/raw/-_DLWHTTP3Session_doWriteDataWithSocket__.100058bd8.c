// -[DLWHTTP3Session doWriteDataWithSocket:] @ 0x100058bd8 size=0xa4
void __cdecl -[DLWHTTP3Session doWriteDataWithSocket:](DLWHTTP3Session *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  DLWHTTP3WritePacket *currentWrite; // x21
  unsigned int v7; // w0
  unsigned int flags; // w9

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
        if ( (flags & 0x20) != 0 )
        {
          self->flags = flags & 0xFFFFFFDF;
          -[DLWHTTP3Session updateAdjustTimer](self, "updateAdjustTimer");
        }
        -[DLWHTTP3Session doWriteData](self, "doWriteData");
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