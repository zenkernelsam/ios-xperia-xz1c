// -[GCDAsyncSocket readDataToData:withTimeout:buffer:bufferOffset:maxLength:tag:] @ 0x10021ba80
void __cdecl -[GCDAsyncSocket readDataToData:withTimeout:buffer:bufferOffset:maxLength:tag:](
        GCDAsyncSocket *self,
        SEL a2,
        id a3,
        double a4,
        id a5,
        unsigned __int64 a6,
        unsigned __int64 a7,
        signed __int64 a8)
{
  id v14; // x19
  id v15; // x20
  GCDAsyncReadPacket *v16; // x0
  NSObject *socketQueue; // x22
  GCDAsyncReadPacket *v18; // x21
  _QWORD v19[5]; // [xsp+0h] [xbp-70h] BYREF
  id v20; // [xsp+28h] [xbp-48h]

  v14 = objc_retain(a3);
  v15 = objc_retain(a5);
  if ( objc_msgSend(v14, "length")
    && (unsigned __int64)objc_msgSend(v15, "length") >= a6
    && (!a7 || (unsigned __int64)objc_msgSend(v14, "length") <= a7) )
  {
    v16 = -[GCDAsyncReadPacket initWithData:startOffset:maxLength:timeout:readLength:terminator:tag:](
            objc_alloc(&OBJC_CLASS___GCDAsyncReadPacket),
            "initWithData:startOffset:maxLength:timeout:readLength:terminator:tag:",
            v15,
            a6,
            a7,
            0,
            v14,
            a8,
            a4);
    socketQueue = (NSObject *)self->socketQueue;
    v19[0] = _NSConcreteStackBlock;
    v19[1] = 3254779904LL;
    v19[2] = sub_10021BBAC;
    v19[3] = &unk_1007186A0;
    v19[4] = self;
    v20 = v16;
    v18 = objc_retain(v16);
    dispatch_async(socketQueue, v19);
    objc_release(v20);
    objc_release(v18);
  }
  objc_release(v15);
  objc_release(v14);
}
