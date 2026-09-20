// -[GCDAsyncUdpSocket beginReceiving:] @ 0x10022ae84
bool __cdecl -[GCDAsyncUdpSocket beginReceiving:](GCDAsyncUdpSocket *self, SEL a2, id *a3)
{
  _QWORD *v5; // x21
  char v6; // w19
  _QWORD v8[7]; // [xsp+8h] [xbp-A8h] BYREF
  __int64 v9; // [xsp+40h] [xbp-70h] BYREF
  __int64 *v10; // [xsp+48h] [xbp-68h]
  __int64 v11; // [xsp+50h] [xbp-60h]
  __int64 (__fastcall *v12)(); // [xsp+58h] [xbp-58h]
  __int64 (__fastcall *v13)(); // [xsp+60h] [xbp-50h]
  id v14; // [xsp+68h] [xbp-48h]
  __int64 v15; // [xsp+70h] [xbp-40h] BYREF
  __int64 *v16; // [xsp+78h] [xbp-38h]
  __int64 v17; // [xsp+80h] [xbp-30h]
  char v18; // [xsp+88h] [xbp-28h]

  v15 = 0;
  v16 = &v15;
  v17 = 0x2020000000LL;
  v18 = 0;
  v9 = 0;
  v10 = &v9;
  v11 = 0x3032000000LL;
  v12 = sub_10022267C;
  v13 = sub_10022268C;
  v14 = 0;
  v8[0] = _NSConcreteStackBlock;
  v8[1] = 3254779904LL;
  v8[2] = sub_10022AFD0;
  v8[3] = &unk_1007189A0;
  v8[4] = self;
  v8[5] = &v9;
  v8[6] = &v15;
  v5 = objc_retainBlock(v8);
  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    dispatch_sync((dispatch_queue_t)self->socketQueue, v5);
    if ( !a3 )
      goto LABEL_4;
    goto LABEL_3;
  }
  ((void (__fastcall *)(_QWORD *))v5[2])(v5);
  if ( a3 )
LABEL_3:
    *a3 = objc_retainAutorelease((id)v10[5]);
LABEL_4:
  v6 = *((_BYTE *)v16 + 24);
  objc_release(v5);
  _Block_object_dispose(&v9, 8);
  objc_release(v14);
  _Block_object_dispose(&v15, 8);
  return v6;
}
