// -[GCDAsyncSocket doWriteData] @ 0x10021db08
void __cdecl -[GCDAsyncSocket doWriteData](GCDAsyncSocket *self, SEL a2)
{
  unsigned int flags; // w8
  bool v3; // zf

  flags = self->flags;
  if ( self->currentWrite )
    v3 = (self->flags & 0x10) == 0;
  else
    v3 = 0;
  if ( !v3 )
  {
    if ( (flags & 0x80) == 0 )
      return;
LABEL_13:
    -[GCDAsyncSocket suspendWriteSource](self, "suspendWriteSource");
    return;
  }
  if ( (flags & 0x80) == 0 )
  {
    -[GCDAsyncSocket resumeWriteSource](self, "resumeWriteSource");
    return;
  }
  if ( (flags & 0x1000) != 0 )
  {
    if ( (flags & 0x800) == 0 )
      goto LABEL_13;
    if ( self->lastSSLHandshakeError == -9803 )
      -[GCDAsyncSocket ssl_continueSSLHandshake](self, "ssl_continueSSLHandshake");
  }
  else if ( (flags & 0x2000) != 0 )
  {
    -[GCDAsyncSocket doWriteSecureData](self, "doWriteSecureData");
  }
  else
  {
    -[GCDAsyncSocket doWriteRawData](self, "doWriteRawData");
  }
}
