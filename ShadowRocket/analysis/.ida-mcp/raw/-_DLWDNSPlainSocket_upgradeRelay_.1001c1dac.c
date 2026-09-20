// -[DLWDNSPlainSocket upgradeRelay] @ 0x1001c1dac size=0xd8
bool __cdecl -[DLWDNSPlainSocket upgradeRelay](DLWDNSPlainSocket *self, SEL a2)
{
  _QWORD *v3; // x19
  OS_dispatch_queue *v4; // x20
  char v5; // w20
  _QWORD v7[6]; // [xsp+0h] [xbp-60h] BYREF
  __int64 v8; // [xsp+30h] [xbp-30h] BYREF
  __int64 *v9; // [xsp+38h] [xbp-28h]
  __int64 v10; // [xsp+40h] [xbp-20h]
  char v11; // [xsp+48h] [xbp-18h]

  v8 = 0;
  v9 = &v8;
  v10 = 0x2020000000LL;
  v11 = 0;
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_1001C1E9C;
  v7[3] = &unk_100718970;
  v7[4] = self;
  v7[5] = &v8;
  v3 = objc_retainBlock(v7);
  if ( dispatch_get_specific(self->super.IsOnSocketQueueOrTargetQueueKey) )
  {
    ((void (__fastcall *)(_QWORD *))v3[2])(v3);
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    dispatch_sync((dispatch_queue_t)v4, v3);
    objc_release(v4);
  }
  v5 = *((_BYTE *)v9 + 24);
  objc_release(v3);
  _Block_object_dispose(&v8, 8);
  return v5;
}