// -[DLWXHTTP3Socket doWriteDataWithSocket:] @ 0x1001c9158
void __cdecl -[DLWXHTTP3Socket doWriteDataWithSocket:](DLWXHTTP3Socket *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  DLWXHTTPWritePacket *currentWrite; // x21
  unsigned int v7; // w0

  v4 = objc_retain(a3);
  v5 = v4;
  if ( self->conn )
  {
    currentWrite = self->currentWrite;
    v7 = (unsigned int)objc_msgSend(v4, "canAcceptBytes");
    if ( currentWrite )
    {
      if ( (v7 & 1) != 0 )
        -[DLWXHTTP3Socket doWriteData](self, "doWriteData");
      else
        objc_msgSend(v5, "resumeWriteSource");
    }
    else if ( v7 )
    {
      objc_msgSend(v5, "suspendWriteSource");
    }
  }
  objc_release(v5);
}
