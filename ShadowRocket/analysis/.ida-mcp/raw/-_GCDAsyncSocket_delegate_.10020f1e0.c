// -[GCDAsyncSocket delegate] @ 0x10020f1e0
GCDAsyncSocketDelegate *__cdecl -[GCDAsyncSocket delegate](GCDAsyncSocket *self, SEL a2)
{
  NSObject *socketQueue; // x0
  id v5; // x19
  _QWORD v6[6]; // [xsp+0h] [xbp-70h] BYREF
  __int64 v7; // [xsp+30h] [xbp-40h] BYREF
  __int64 *v8; // [xsp+38h] [xbp-38h]
  __int64 v9; // [xsp+40h] [xbp-30h]
  __int64 (__fastcall *v10)(); // [xsp+48h] [xbp-28h]
  __int64 (__fastcall *v11)(); // [xsp+50h] [xbp-20h]
  id v12; // [xsp+58h] [xbp-18h]

  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    return (GCDAsyncSocketDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->delegate));
  v7 = 0;
  v8 = &v7;
  v9 = 0x3032000000LL;
  v10 = sub_10020F2B0;
  v11 = sub_10020F2C0;
  v12 = 0;
  socketQueue = (NSObject *)self->socketQueue;
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_10020F2C8;
  v6[3] = &unk_100718970;
  v6[4] = self;
  v6[5] = &v7;
  dispatch_sync(socketQueue, v6);
  v5 = objc_retain((id)v8[5]);
  _Block_object_dispose(&v7, 8);
  objc_release(v12);
  return (GCDAsyncSocketDelegate *)objc_autoreleaseReturnValue(v5);
}
