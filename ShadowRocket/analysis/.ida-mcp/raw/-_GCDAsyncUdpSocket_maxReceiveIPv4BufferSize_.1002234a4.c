// -[GCDAsyncUdpSocket maxReceiveIPv4BufferSize] @ 0x1002234a4
unsigned __int16 __cdecl -[GCDAsyncUdpSocket maxReceiveIPv4BufferSize](GCDAsyncUdpSocket *self, SEL a2)
{
  _QWORD *v3; // x20
  unsigned __int16 v4; // w19
  _QWORD v6[6]; // [xsp+0h] [xbp-60h] BYREF
  __int64 v7; // [xsp+30h] [xbp-30h] BYREF
  __int64 *v8; // [xsp+38h] [xbp-28h]
  __int64 v9; // [xsp+40h] [xbp-20h]
  __int16 v10; // [xsp+48h] [xbp-18h]

  v7 = 0;
  v8 = &v7;
  v9 = 0x2020000000LL;
  v10 = 0;
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_10022357C;
  v6[3] = &unk_100718970;
  v6[4] = self;
  v6[5] = &v7;
  v3 = objc_retainBlock(v6);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v3[2])(v3);
  else
    dispatch_sync((dispatch_queue_t)self->socketQueue, v3);
  v4 = *((_WORD *)v8 + 12);
  objc_release(v3);
  _Block_object_dispose(&v7, 8);
  return v4;
}
