// -[GCDAsyncSocket isDelegateLookupEnabled] @ 0x10020f764
bool __cdecl -[GCDAsyncSocket isDelegateLookupEnabled](GCDAsyncSocket *self, SEL a2)
{
  GCDAsyncSocket *v2; // x19
  NSObject *socketQueue; // x0
  _QWORD v5[6]; // [xsp+0h] [xbp-60h] BYREF
  __int64 v6; // [xsp+30h] [xbp-30h] BYREF
  __int64 *v7; // [xsp+38h] [xbp-28h]
  __int64 v8; // [xsp+40h] [xbp-20h]
  char v9; // [xsp+48h] [xbp-18h]

  v2 = self;
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    LODWORD(v2) = (v2->config >> 9) & 1;
  }
  else
  {
    v6 = 0;
    v7 = &v6;
    v8 = 0x2020000000LL;
    v9 = 0;
    socketQueue = (NSObject *)v2->socketQueue;
    v5[0] = _NSConcreteStackBlock;
    v5[1] = 3254779904LL;
    v5[2] = sub_10020F80C;
    v5[3] = &unk_100718970;
    v5[4] = v2;
    v5[5] = &v6;
    dispatch_sync(socketQueue, v5);
    LOBYTE(v2) = *((_BYTE *)v7 + 24);
    _Block_object_dispose(&v6, 8);
  }
  return (unsigned __int8)v2 & 1;
}
