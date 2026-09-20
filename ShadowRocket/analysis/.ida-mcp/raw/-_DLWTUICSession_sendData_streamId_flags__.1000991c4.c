// -[DLWTUICSession sendData:streamId:flags:] @ 0x1000991c4 size=0xc8
// local variable allocation has failed, the output may be wrong!
signed __int64 __cdecl -[DLWTUICSession sendData:streamId:flags:](
        DLWTUICSession *self,
        SEL a2,
        id a3,
        signed __int64 a4,
        unsigned int a5)
{
  __int64 v5; // x22
  id v8; // x19
  signed __int64 v9; // x22
  DLWTUICWritePacket *v10; // x21

  v5 = *(_QWORD *)&a5;
  v8 = objc_retain(a3);
  v9 = -[DLWTUICSession sendBytes:length:streamId:flags:](
         self,
         "sendBytes:length:streamId:flags:",
         objc_msgSend(objc_retainAutorelease(v8), "bytes"),
         objc_msgSend(v8, "length"),
         a4,
         v5);
  if ( v9 >= 1 )
  {
    v10 = -[DLWTUICWritePacket initWithData:streamId:number:datagram:](
            objc_alloc(&OBJC_CLASS___DLWTUICWritePacket),
            "initWithData:streamId:number:datagram:",
            v8,
            a4,
            0,
            0);
    v10->bytesDone = v9;
    -[NSMutableArray addObject:](self->ackQueue, "addObject:", v10);
    objc_release(v10);
  }
  objc_release(v8);
  return v9;
}