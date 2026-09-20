// -[DLWSSHWritePacket initWithData:streamId:number:datagram:] @ 0x1000e504c
DLWSSHWritePacket *__cdecl -[DLWSSHWritePacket initWithData:streamId:number:datagram:](
        DLWSSHWritePacket *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5,
        bool a6)
{
  _BOOL4 v6; // w24
  id v11; // x19
  DLWSSHWritePacket *v12; // x0
  DLWSSHWritePacket *v13; // x20
  __int64 v15; // x0
  NSData *v16; // x0
  NSData *v17; // x22
  NSData *buffer; // x0
  __int16 v19; // [xsp+Eh] [xbp-42h] BYREF
  objc_super v20; // [xsp+10h] [xbp-40h] BYREF

  v6 = a6;
  v11 = objc_retain(a3);
  v20.receiver = self;
  v20.super_class = (Class)&OBJC_CLASS___DLWSSHWritePacket;
  v12 = -[DLWSSHWritePacket init](&v20, "init");
  v13 = v12;
  if ( v12 )
  {
    v12->bytesDone = 0;
    v12->streamId = a4;
    v12->number = a5;
    v12->datagram = v6;
    if ( v6 && a5 && a5 != 0x7FFFFFFFFFFFFFFFLL )
    {
      v15 = objc_opt_class(&OBJC_CLASS___NSMutableData);
      if ( (objc_opt_isKindOfClass(v11, v15) & 1) != 0 )
        v16 = (NSData *)objc_retain(v11);
      else
        v16 = (NSData *)objc_msgSend(v11, "mutableCopy");
      v17 = v16;
      v19 = a4;
      -[NSData replaceBytesInRange:withBytes:length:](v16, "replaceBytesInRange:withBytes:length:", 3, 2, &v19, 2);
      buffer = v13->buffer;
      v13->buffer = v17;
      objc_release(buffer);
    }
    else
    {
      objc_storeStrong((id *)&v12->buffer, a3);
    }
  }
  objc_release(v11);
  return v13;
}
