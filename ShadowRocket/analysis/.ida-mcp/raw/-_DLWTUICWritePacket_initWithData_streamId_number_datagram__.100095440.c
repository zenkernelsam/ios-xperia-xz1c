// -[DLWTUICWritePacket initWithData:streamId:number:datagram:] @ 0x100095440
DLWTUICWritePacket *__cdecl -[DLWTUICWritePacket initWithData:streamId:number:datagram:](
        DLWTUICWritePacket *self,
        SEL a2,
        id a3,
        unsigned int a4,
        bool a5,
        bool a6)
{
  _BOOL4 v7; // w20
  id v11; // x21
  DLWTUICWritePacket *v12; // x0
  DLWTUICWritePacket *v13; // x24
  objc_super v15; // [xsp+0h] [xbp-40h] BYREF

  v7 = a5;
  v11 = objc_retain(a3);
  v15.receiver = self;
  v15.super_class = (Class)&OBJC_CLASS___DLWTUICWritePacket;
  v12 = -[DLWTUICWritePacket init](&v15, "init");
  v13 = v12;
  if ( v12 )
  {
    objc_storeStrong((id *)&v12->buffer, a3);
    v13->bytesDone = 0;
    v13->streamId = a4;
    v13->number = v7;
    v13->datagram = a6;
  }
  objc_release(v11);
  return v13;
}
