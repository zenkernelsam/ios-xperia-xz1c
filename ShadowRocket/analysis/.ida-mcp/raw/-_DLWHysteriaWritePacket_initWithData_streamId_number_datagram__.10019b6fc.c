// -[DLWHysteriaWritePacket initWithData:streamId:number:datagram:] @ 0x10019b6fc
DLWHysteriaWritePacket *__cdecl -[DLWHysteriaWritePacket initWithData:streamId:number:datagram:](
        DLWHysteriaWritePacket *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5,
        bool a6)
{
  id v11; // x22
  DLWHysteriaWritePacket *v12; // x0
  DLWHysteriaWritePacket *v13; // x24
  objc_super v15; // [xsp+0h] [xbp-40h] BYREF

  v11 = objc_retain(a3);
  v15.receiver = self;
  v15.super_class = (Class)&OBJC_CLASS___DLWHysteriaWritePacket;
  v12 = -[DLWHysteriaWritePacket init](&v15, "init");
  v13 = v12;
  if ( v12 )
  {
    objc_storeStrong((id *)&v12->buffer, a3);
    v13->bytesDone = 0;
    v13->streamId = a4;
    v13->number = a5;
    v13->datagram = a6;
  }
  objc_release(v11);
  return v13;
}
