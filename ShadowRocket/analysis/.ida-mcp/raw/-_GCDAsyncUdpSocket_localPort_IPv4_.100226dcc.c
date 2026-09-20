// -[GCDAsyncUdpSocket localPort_IPv4] @ 0x100226dcc
unsigned __int16 __cdecl -[GCDAsyncUdpSocket localPort_IPv4](GCDAsyncUdpSocket *self, SEL a2)
{
  _QWORD *v3; // x19
  NSObject *socketQueue; // x20
  unsigned __int16 v5; // w20
  _QWORD block[4]; // [xsp+8h] [xbp-A8h] BYREF
  id v8; // [xsp+28h] [xbp-88h]
  _QWORD v9[6]; // [xsp+30h] [xbp-80h] BYREF
  __int64 v10; // [xsp+60h] [xbp-50h] BYREF
  __int64 *v11; // [xsp+68h] [xbp-48h]
  __int64 v12; // [xsp+70h] [xbp-40h]
  __int16 v13; // [xsp+78h] [xbp-38h]

  v10 = 0;
  v11 = &v10;
  v12 = 0x2020000000LL;
  v13 = 0;
  v9[0] = _NSConcreteStackBlock;
  v9[1] = 3254779904LL;
  v9[2] = sub_100226EE8;
  v9[3] = &unk_100718970;
  v9[4] = self;
  v9[5] = &v10;
  v3 = objc_retainBlock(v9);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    ((void (__fastcall *)(_QWORD *))v3[2])(v3);
  }
  else
  {
    socketQueue = (NSObject *)self->socketQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100226F1C;
    block[3] = &unk_100718508;
    v8 = objc_retain(v3);
    dispatch_sync(socketQueue, block);
    objc_release(v8);
  }
  v5 = *((_WORD *)v11 + 12);
  objc_release(v3);
  _Block_object_dispose(&v10, 8);
  return v5;
}
