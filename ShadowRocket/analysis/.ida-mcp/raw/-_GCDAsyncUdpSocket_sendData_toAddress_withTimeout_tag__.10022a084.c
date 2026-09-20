// -[GCDAsyncUdpSocket sendData:toAddress:withTimeout:tag:] @ 0x10022a084
void __cdecl -[GCDAsyncUdpSocket sendData:toAddress:withTimeout:tag:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id a3,
        id a4,
        double a5,
        signed __int64 a6)
{
  id v10; // x19
  id v11; // x20
  GCDAsyncUdpSendPacket *v12; // x23
  NSObject *socketQueue; // x22
  GCDAsyncUdpSendPacket *v14; // x21
  _QWORD v15[5]; // [xsp+0h] [xbp-70h] BYREF
  id v16; // [xsp+28h] [xbp-48h]

  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  if ( objc_msgSend(v10, "length") )
  {
    v12 = -[GCDAsyncUdpSendPacket initWithData:timeout:tag:](
            objc_alloc(&OBJC_CLASS___GCDAsyncUdpSendPacket),
            "initWithData:timeout:tag:",
            v10,
            a6,
            a5);
    v12->addressFamily = +[GCDAsyncUdpSocket familyFromAddress:](
                           &OBJC_CLASS___GCDAsyncUdpSocket,
                           "familyFromAddress:",
                           v11);
    objc_storeStrong((id *)&v12->address, a4);
    socketQueue = (NSObject *)self->socketQueue;
    v15[0] = _NSConcreteStackBlock;
    v15[1] = 3254779904LL;
    v15[2] = sub_10022A19C;
    v15[3] = &unk_1007186A0;
    v15[4] = self;
    v16 = v12;
    v14 = objc_retain(v12);
    dispatch_async(socketQueue, v15);
    objc_release(v16);
    objc_release(v14);
  }
  objc_release(v11);
  objc_release(v10);
}
