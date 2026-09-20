// -[GCDAsyncUdpSendPacket initWithData:timeout:tag:] @ 0x10022221c
GCDAsyncUdpSendPacket *__cdecl -[GCDAsyncUdpSendPacket initWithData:timeout:tag:](
        GCDAsyncUdpSendPacket *self,
        SEL a2,
        id a3,
        double a4,
        signed __int64 a5)
{
  id v9; // x20
  GCDAsyncUdpSendPacket *v10; // x0
  GCDAsyncUdpSendPacket *v11; // x22
  objc_super v13; // [xsp+0h] [xbp-40h] BYREF

  v9 = objc_retain(a3);
  v13.receiver = self;
  v13.super_class = (Class)&OBJC_CLASS___GCDAsyncUdpSendPacket;
  v10 = -[GCDAsyncUdpSendPacket init](&v13, "init");
  v11 = v10;
  if ( v10 )
  {
    objc_storeStrong((id *)&v10->buffer, a3);
    v11->timeout = a4;
    v11->tag = a5;
    v11->resolveInProgress = 0;
  }
  objc_release(v9);
  return v11;
}
