// -[GCDAsyncSocket ssl_startHandshake] @ 0x100220bc4
void __cdecl -[GCDAsyncSocket ssl_startHandshake](GCDAsyncSocket *self, SEL a2)
{
  GCDAsyncSocketPreBuffer *v3; // x0
  GCDAsyncSocketPreBuffer *sslPreBuffer; // x8
  GCDAsyncSocketPreBuffer *preBuffer; // x0
  void *v6; // x0
  size_t v7; // x20

  if ( !self->sslPreBuffer )
  {
    v3 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
           objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
           "initWithCapacity:",
           4096);
    sslPreBuffer = self->sslPreBuffer;
    self->sslPreBuffer = v3;
    objc_release(sslPreBuffer);
  }
  preBuffer = self->preBuffer;
  if ( preBuffer )
  {
    v6 = -[GCDAsyncSocketPreBuffer availableBytes](preBuffer, "availableBytes");
    if ( v6 )
    {
      v7 = (size_t)v6;
      -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->sslPreBuffer, "ensureCapacityForWrite:", v6);
      memcpy(
        -[GCDAsyncSocketPreBuffer writeBuffer](self->sslPreBuffer, "writeBuffer"),
        -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer"),
        v7);
      -[GCDAsyncSocketPreBuffer didRead:](self->preBuffer, "didRead:", v7);
      -[GCDAsyncSocketPreBuffer didWrite:](self->sslPreBuffer, "didWrite:", v7);
    }
  }
  *(_QWORD *)&self->sslErrCode = 0;
  -[GCDAsyncSocket ssl_continueSSLHandshake](self, "ssl_continueSSLHandshake");
}
