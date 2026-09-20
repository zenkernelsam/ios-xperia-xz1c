// -[DLWQuicSocket connectedHost] @ 0x100041f04
NSString *__cdecl -[DLWQuicSocket connectedHost](DLWQuicSocket *self, SEL a2)
{
  id v3; // x0
  NSObject *socketQueue; // x0
  id v5; // x19
  _QWORD v7[6]; // [xsp+0h] [xbp-70h] BYREF
  __int64 v8; // [xsp+30h] [xbp-40h] BYREF
  __int64 *v9; // [xsp+38h] [xbp-38h]
  __int64 v10; // [xsp+40h] [xbp-30h]
  __int64 (__fastcall *v11)(); // [xsp+48h] [xbp-28h]
  __int64 (__fastcall *v12)(); // [xsp+50h] [xbp-20h]
  id v13; // [xsp+58h] [xbp-18h]

  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    v8 = 0;
    v9 = &v8;
    v10 = 0x3032000000LL;
    v11 = sub_10003E7DC;
    v12 = sub_10003E7EC;
    v13 = 0;
    socketQueue = (NSObject *)self->socketQueue;
    v7[0] = _NSConcreteStackBlock;
    v7[1] = 3254779904LL;
    v7[2] = sub_100042010;
    v7[3] = &unk_100718970;
    v7[4] = self;
    v7[5] = &v8;
    dispatch_sync(socketQueue, v7);
    v5 = objc_retain((id)v9[5]);
    _Block_object_dispose(&v8, 8);
    objc_release(v13);
    return (NSString *)objc_autoreleaseReturnValue(v5);
  }
  if ( self->socket4FD != -1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket connectedHostFromSocket4:](self, "connectedHostFromSocket4:"));
    return (NSString *)objc_autoreleaseReturnValue(v3);
  }
  if ( self->socket6FD != -1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket connectedHostFromSocket6:](self, "connectedHostFromSocket6:"));
    return (NSString *)objc_autoreleaseReturnValue(v3);
  }
  return (NSString *)objc_autoreleaseReturnValue(0);
}
