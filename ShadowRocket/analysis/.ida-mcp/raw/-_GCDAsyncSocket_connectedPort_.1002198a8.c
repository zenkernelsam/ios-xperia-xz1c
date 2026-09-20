// -[GCDAsyncSocket connectedPort] @ 0x1002198a8
unsigned __int16 __cdecl -[GCDAsyncSocket connectedPort](GCDAsyncSocket *self, SEL a2)
{
  NSObject *socketQueue; // x0
  unsigned __int16 v5; // w19
  _QWORD v6[6]; // [xsp+0h] [xbp-60h] BYREF
  __int64 v7; // [xsp+30h] [xbp-30h] BYREF
  __int64 *v8; // [xsp+38h] [xbp-28h]
  __int64 v9; // [xsp+40h] [xbp-20h]
  __int16 v10; // [xsp+48h] [xbp-18h]

  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    v7 = 0;
    v8 = &v7;
    v9 = 0x2020000000LL;
    v10 = 0;
    socketQueue = (NSObject *)self->socketQueue;
    v6[0] = _NSConcreteStackBlock;
    v6[1] = 3254779904LL;
    v6[2] = sub_1002199B4;
    v6[3] = &unk_100718970;
    v6[4] = self;
    v6[5] = &v7;
    dispatch_sync(socketQueue, v6);
    v5 = *((_WORD *)v8 + 12);
    _Block_object_dispose(&v7, 8);
    return v5;
  }
  if ( (self->config & 0x10) != 0 )
  {
    +[GCDAsyncSocket getHost:port:fromAddress:](
      &OBJC_CLASS___GCDAsyncSocket,
      "getHost:port:fromAddress:",
      0,
      &v7,
      self->connectAddress);
    return v7;
  }
  if ( self->socket4FD != -1 )
    return -[GCDAsyncSocket connectedPortFromSocket4:](self, "connectedPortFromSocket4:");
  if ( self->socket6FD == -1 )
    return 0;
  return -[GCDAsyncSocket connectedPortFromSocket6:](self, "connectedPortFromSocket6:");
}
