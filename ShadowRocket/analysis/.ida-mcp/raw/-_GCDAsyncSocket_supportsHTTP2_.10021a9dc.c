// -[GCDAsyncSocket supportsHTTP2] @ 0x10021a9dc
bool __cdecl -[GCDAsyncSocket supportsHTTP2](GCDAsyncSocket *self, SEL a2)
{
  char v3; // w19
  NSObject *socketQueue; // x0
  id v6; // x19
  unsigned __int8 v7; // w20
  _QWORD v8[6]; // [xsp+0h] [xbp-60h] BYREF
  __int64 v9; // [xsp+30h] [xbp-30h] BYREF
  __int64 *v10; // [xsp+38h] [xbp-28h]
  __int64 v11; // [xsp+40h] [xbp-20h]

  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    v9 = 0;
    v10 = &v9;
    v11 = 0x2020000000LL;
    socketQueue = (NSObject *)self->socketQueue;
    v8[0] = _NSConcreteStackBlock;
    v8[1] = 3254779904LL;
    v8[2] = sub_10021AABC;
    v8[3] = &unk_100718970;
    v8[4] = self;
    v8[5] = &v9;
    dispatch_sync(socketQueue, v8);
    v3 = *((_BYTE *)v10 + 24);
    _Block_object_dispose(&v9, 8);
    return v3 & 1;
  }
  if ( (self->flags & 0x2000) == 0 )
  {
    v3 = 0;
    return v3 & 1;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket ssl_alpn](self, "ssl_alpn"));
  v7 = (unsigned __int8)objc_msgSend(CFSTR("h2"), "isEqualToString:", v6);
  objc_release(v6);
  return v7;
}
