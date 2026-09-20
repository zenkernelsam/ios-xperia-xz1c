// -[GCDAsyncSocket connectedHost] @ 0x1002196a4
NSString *__cdecl -[GCDAsyncSocket connectedHost](GCDAsyncSocket *self, SEL a2)
{
  id v3; // x0
  NSObject *socketQueue; // x0
  id v5; // x19
  _QWORD block[6]; // [xsp+8h] [xbp-78h] BYREF
  __int64 v8; // [xsp+38h] [xbp-48h] BYREF
  __int64 *v9; // [xsp+40h] [xbp-40h]
  __int64 v10; // [xsp+48h] [xbp-38h]
  __int64 (__fastcall *v11)(); // [xsp+50h] [xbp-30h]
  __int64 (__fastcall *v12)(); // [xsp+58h] [xbp-28h]
  id v13; // [xsp+60h] [xbp-20h]
  id v14; // [xsp+68h] [xbp-18h] BYREF

  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    v8 = 0;
    v9 = &v8;
    v10 = 0x3032000000LL;
    v11 = sub_10020F2B0;
    v12 = sub_10020F2C0;
    v13 = 0;
    socketQueue = (NSObject *)self->socketQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1002197E0;
    block[3] = &unk_100718970;
    block[4] = self;
    block[5] = &v8;
    dispatch_sync(socketQueue, block);
    v5 = objc_retain((id)v9[5]);
    _Block_object_dispose(&v8, 8);
    objc_release(v13);
    return (NSString *)objc_autoreleaseReturnValue(v5);
  }
  if ( (self->config & 0x10) != 0 )
  {
    v14 = 0;
    +[GCDAsyncSocket getHost:port:fromAddress:](
      &OBJC_CLASS___GCDAsyncSocket,
      "getHost:port:fromAddress:",
      &v14,
      0,
      self->connectAddress);
    v3 = objc_retain(v14);
    return (NSString *)objc_autoreleaseReturnValue(v3);
  }
  if ( self->socket4FD != -1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket connectedHostFromSocket4:](self, "connectedHostFromSocket4:"));
    return (NSString *)objc_autoreleaseReturnValue(v3);
  }
  if ( self->socket6FD != -1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket connectedHostFromSocket6:](self, "connectedHostFromSocket6:"));
    return (NSString *)objc_autoreleaseReturnValue(v3);
  }
  return (NSString *)objc_autoreleaseReturnValue(0);
}
