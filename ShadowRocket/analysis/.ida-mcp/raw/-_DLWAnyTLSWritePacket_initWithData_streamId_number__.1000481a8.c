// -[DLWAnyTLSWritePacket initWithData:streamId:number:] @ 0x1000481a8
DLWAnyTLSWritePacket *__cdecl -[DLWAnyTLSWritePacket initWithData:streamId:number:](
        DLWAnyTLSWritePacket *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5)
{
  id v9; // x21
  DLWAnyTLSWritePacket *v10; // x0
  DLWAnyTLSWritePacket *v11; // x23
  objc_super v13; // [xsp+0h] [xbp-40h] BYREF

  v9 = objc_retain(a3);
  v13.receiver = self;
  v13.super_class = (Class)&OBJC_CLASS___DLWAnyTLSWritePacket;
  v10 = -[DLWAnyTLSWritePacket init](&v13, "init");
  v11 = v10;
  if ( v10 )
  {
    objc_storeStrong((id *)&v10->buffer, a3);
    v11->bytesDone = 0;
    v11->streamId = a4;
    v11->number = a5;
  }
  objc_release(v9);
  return v11;
}
