// -[GCDAsyncUdpSocket setReceiveFilter:withQueue:isAsynchronous:] @ 0x10022b1d0
void __cdecl -[GCDAsyncUdpSocket setReceiveFilter:withQueue:isAsynchronous:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id a3,
        id a4,
        bool a5)
{
  id v8; // x19
  id v9; // x20
  void *v10; // x23
  id v11; // x24
  id v12; // x23
  id v13; // x24
  _QWORD *v14; // x22
  _QWORD v15[5]; // [xsp+0h] [xbp-70h] BYREF
  id v16; // [xsp+28h] [xbp-48h]
  id v17; // [xsp+30h] [xbp-40h]
  bool v18; // [xsp+38h] [xbp-38h]

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( v8 )
  {
    v10 = objc_msgSend(v8, "copy");
    v11 = objc_retain(v9);
  }
  else
  {
    v11 = 0;
    v10 = 0;
  }
  v15[0] = _NSConcreteStackBlock;
  v15[1] = 3254779904LL;
  v15[2] = sub_10022B30C;
  v15[3] = &unk_10071E658;
  v15[4] = self;
  v12 = objc_retain(v10);
  v17 = v12;
  v13 = objc_retain(v11);
  v16 = v13;
  v18 = a5;
  v14 = objc_retainBlock(v15);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v14[2])(v14);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v14);
  objc_release(v14);
  objc_release(v16);
  objc_release(v17);
  objc_release(v13);
  objc_release(v12);
  objc_release(v9);
  objc_release(v8);
}
