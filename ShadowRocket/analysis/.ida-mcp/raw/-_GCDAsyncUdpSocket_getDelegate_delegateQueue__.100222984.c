// -[GCDAsyncUdpSocket getDelegate:delegateQueue:] @ 0x100222984
void __cdecl -[GCDAsyncUdpSocket getDelegate:delegateQueue:](GCDAsyncUdpSocket *self, SEL a2, id *a3, id *a4)
{
  NSObject *socketQueue; // x0
  _QWORD block[7]; // [xsp+8h] [xbp-B8h] BYREF
  __int64 v9; // [xsp+40h] [xbp-80h] BYREF
  __int64 *v10; // [xsp+48h] [xbp-78h]
  __int64 v11; // [xsp+50h] [xbp-70h]
  __int64 (__fastcall *v12)(); // [xsp+58h] [xbp-68h]
  __int64 (__fastcall *v13)(); // [xsp+60h] [xbp-60h]
  id v14; // [xsp+68h] [xbp-58h]
  __int64 v15; // [xsp+70h] [xbp-50h] BYREF
  __int64 *v16; // [xsp+78h] [xbp-48h]
  __int64 v17; // [xsp+80h] [xbp-40h]
  __int64 (__fastcall *v18)(); // [xsp+88h] [xbp-38h]
  __int64 (__fastcall *v19)(); // [xsp+90h] [xbp-30h]
  id v20; // [xsp+98h] [xbp-28h]

  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    if ( a3 )
      *a3 = objc_autorelease(objc_loadWeakRetained(&self->delegate));
    if ( a4 )
      *a4 = objc_retainAutorelease(self->delegateQueue);
  }
  else
  {
    v15 = 0;
    v16 = &v15;
    v17 = 0x3032000000LL;
    v18 = sub_10022267C;
    v19 = sub_10022268C;
    v20 = 0;
    v9 = 0;
    v10 = &v9;
    v11 = 0x3032000000LL;
    v12 = sub_10022267C;
    v13 = sub_10022268C;
    v14 = 0;
    socketQueue = (NSObject *)self->socketQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100222ABC;
    block[3] = &unk_1007189A0;
    block[4] = self;
    block[5] = &v15;
    block[6] = &v9;
    dispatch_sync(socketQueue, block);
    if ( a3 )
      *a3 = objc_retainAutorelease((id)v16[5]);
    if ( a4 )
      *a4 = objc_retainAutorelease((id)v10[5]);
    _Block_object_dispose(&v9, 8);
    objc_release(v14);
    _Block_object_dispose(&v15, 8);
    objc_release(v20);
  }
}
