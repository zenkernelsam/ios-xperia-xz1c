// -[GCDAsyncSocket isIPv4] @ 0x10021a790
bool __cdecl -[GCDAsyncSocket isIPv4](GCDAsyncSocket *self, SEL a2)
{
  char v3; // w19
  NSObject *socketQueue; // x0
  _QWORD v6[6]; // [xsp+0h] [xbp-60h] BYREF
  __int64 v7; // [xsp+30h] [xbp-30h] BYREF
  __int64 *v8; // [xsp+38h] [xbp-28h]
  __int64 v9; // [xsp+40h] [xbp-20h]
  char v10; // [xsp+48h] [xbp-18h]

  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    v3 = self->socket4FD != -1;
  }
  else
  {
    v7 = 0;
    v8 = &v7;
    v9 = 0x2020000000LL;
    v10 = 0;
    socketQueue = (NSObject *)self->socketQueue;
    v6[0] = _NSConcreteStackBlock;
    v6[1] = 3254779904LL;
    v6[2] = sub_10021A83C;
    v6[3] = &unk_100718970;
    v6[4] = self;
    v6[5] = &v7;
    dispatch_sync(socketQueue, v6);
    v3 = *((_BYTE *)v8 + 24);
    _Block_object_dispose(&v7, 8);
  }
  return v3 & 1;
}
