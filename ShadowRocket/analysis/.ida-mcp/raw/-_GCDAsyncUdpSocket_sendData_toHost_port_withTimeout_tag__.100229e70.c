// -[GCDAsyncUdpSocket sendData:toHost:port:withTimeout:tag:] @ 0x100229e70
// local variable allocation has failed, the output may be wrong!
void __cdecl -[GCDAsyncUdpSocket sendData:toHost:port:withTimeout:tag:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5,
        double a6,
        signed __int64 a7)
{
  __int64 v9; // x22
  id v12; // x19
  id v13; // x20
  GCDAsyncUdpSendPacket *v14; // x0
  GCDAsyncUdpSendPacket *v15; // x23
  NSObject *socketQueue; // x22
  GCDAsyncUdpSendPacket *v17; // x21
  _QWORD v18[5]; // [xsp+0h] [xbp-A0h] BYREF
  id v19; // [xsp+28h] [xbp-78h]
  _QWORD v20[4]; // [xsp+30h] [xbp-70h] BYREF
  id v21; // [xsp+50h] [xbp-50h]
  GCDAsyncUdpSocket *v22; // [xsp+58h] [xbp-48h]

  v9 = a5;
  v12 = objc_retain(a3);
  v13 = objc_retain(a4);
  if ( objc_msgSend(v12, "length") )
  {
    v14 = -[GCDAsyncUdpSendPacket initWithData:timeout:tag:](
            objc_alloc(&OBJC_CLASS___GCDAsyncUdpSendPacket),
            "initWithData:timeout:tag:",
            v12,
            a7,
            a6);
    v14->resolveInProgress = 1;
    v20[0] = _NSConcreteStackBlock;
    v20[1] = 3254779904LL;
    v20[2] = sub_100229FB4;
    v20[3] = &unk_10071E5C8;
    v15 = objc_retain(v14);
    v21 = v15;
    v22 = self;
    -[GCDAsyncUdpSocket asyncResolveHost:port:withCompletionBlock:](
      self,
      "asyncResolveHost:port:withCompletionBlock:",
      v13,
      v9,
      v20);
    socketQueue = (NSObject *)self->socketQueue;
    v18[0] = _NSConcreteStackBlock;
    v18[1] = 3254779904LL;
    v18[2] = sub_10022A048;
    v18[3] = &unk_1007186A0;
    v18[4] = self;
    v19 = v15;
    v17 = objc_retain(v15);
    dispatch_async(socketQueue, v18);
    objc_release(v19);
    objc_release(v21);
    objc_release(v17);
  }
  objc_release(v13);
  objc_release(v12);
}
