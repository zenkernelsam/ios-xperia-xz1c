// -[GCDAsyncUdpSocket setDelegate:delegateQueue:synchronously:] @ 0x100222b10
void __cdecl -[GCDAsyncUdpSocket setDelegate:delegateQueue:synchronously:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id a3,
        id a4,
        bool a5)
{
  _BOOL4 v5; // w21
  id v8; // x20
  id v9; // x23
  id v10; // x19
  id v11; // x20
  _QWORD *v12; // x23
  NSObject *socketQueue; // x0
  _QWORD v14[5]; // [xsp+8h] [xbp-68h] BYREF
  id v15; // [xsp+30h] [xbp-40h]
  id v16; // [xsp+38h] [xbp-38h]

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v14[0] = _NSConcreteStackBlock;
  v14[1] = 3254779904LL;
  v14[2] = sub_100222C1C;
  v14[3] = &unk_100718890;
  v14[4] = self;
  v10 = objc_retain(v8);
  v15 = v10;
  v11 = objc_retain(v9);
  v16 = v11;
  v12 = objc_retainBlock(v14);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    ((void (__fastcall *)(_QWORD *))v12[2])(v12);
  }
  else
  {
    socketQueue = (NSObject *)self->socketQueue;
    if ( v5 )
      dispatch_sync(socketQueue, v12);
    else
      dispatch_async(socketQueue, v12);
  }
  objc_release(v12);
  objc_release(v16);
  objc_release(v15);
  objc_release(v11);
  objc_release(v10);
}
