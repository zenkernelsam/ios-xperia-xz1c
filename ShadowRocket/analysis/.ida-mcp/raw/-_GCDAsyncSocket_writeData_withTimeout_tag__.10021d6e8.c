// -[GCDAsyncSocket writeData:withTimeout:tag:] @ 0x10021d6e8
void __cdecl -[GCDAsyncSocket writeData:withTimeout:tag:](
        GCDAsyncSocket *self,
        SEL a2,
        id a3,
        double a4,
        signed __int64 a5)
{
  id v8; // x19
  GCDAsyncWritePacket *v9; // x0
  NSObject *socketQueue; // x21
  GCDAsyncWritePacket *v11; // x20
  _QWORD v12[5]; // [xsp+0h] [xbp-60h] BYREF
  id v13; // [xsp+28h] [xbp-38h]

  v8 = objc_retain(a3);
  if ( objc_msgSend(v8, "length") )
  {
    v9 = -[GCDAsyncWritePacket initWithData:timeout:tag:](
           objc_alloc(&OBJC_CLASS___GCDAsyncWritePacket),
           "initWithData:timeout:tag:",
           v8,
           a5,
           a4);
    socketQueue = (NSObject *)self->socketQueue;
    v12[0] = _NSConcreteStackBlock;
    v12[1] = 3254779904LL;
    v12[2] = sub_10021D7B4;
    v12[3] = &unk_1007186A0;
    v12[4] = self;
    v13 = v9;
    v11 = objc_retain(v9);
    dispatch_async(socketQueue, v12);
    objc_release(v13);
    objc_release(v11);
  }
  objc_release(v8);
}
