// -[GCDAsyncUdpSocket enableBroadcast:error:] @ 0x100229afc
bool __cdecl -[GCDAsyncUdpSocket enableBroadcast:error:](GCDAsyncUdpSocket *self, SEL a2, bool a3, id *a4)
{
  _QWORD *v6; // x21
  char v7; // w19
  _QWORD v9[7]; // [xsp+0h] [xbp-B0h] BYREF
  bool v10; // [xsp+38h] [xbp-78h]
  __int64 v11; // [xsp+40h] [xbp-70h] BYREF
  __int64 *v12; // [xsp+48h] [xbp-68h]
  __int64 v13; // [xsp+50h] [xbp-60h]
  __int64 (__fastcall *v14)(); // [xsp+58h] [xbp-58h]
  __int64 (__fastcall *v15)(); // [xsp+60h] [xbp-50h]
  id v16; // [xsp+68h] [xbp-48h]
  __int64 v17; // [xsp+70h] [xbp-40h] BYREF
  __int64 *v18; // [xsp+78h] [xbp-38h]
  __int64 v19; // [xsp+80h] [xbp-30h]
  char v20; // [xsp+88h] [xbp-28h]

  v17 = 0;
  v18 = &v17;
  v19 = 0x2020000000LL;
  v20 = 0;
  v11 = 0;
  v12 = &v11;
  v13 = 0x3032000000LL;
  v14 = sub_10022267C;
  v15 = sub_10022268C;
  v16 = 0;
  v9[0] = _NSConcreteStackBlock;
  v9[1] = 3254779904LL;
  v9[2] = sub_100229C4C;
  v9[3] = &unk_10071E628;
  v9[4] = self;
  v9[5] = &v11;
  v10 = a3;
  v9[6] = &v17;
  v6 = objc_retainBlock(v9);
  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    dispatch_sync((dispatch_queue_t)self->socketQueue, v6);
    if ( !a4 )
      goto LABEL_4;
    goto LABEL_3;
  }
  ((void (__fastcall *)(_QWORD *))v6[2])(v6);
  if ( a4 )
LABEL_3:
    *a4 = objc_retainAutorelease((id)v12[5]);
LABEL_4:
  v7 = *((_BYTE *)v18 + 24);
  objc_release(v6);
  _Block_object_dispose(&v11, 8);
  objc_release(v16);
  _Block_object_dispose(&v17, 8);
  return v7;
}
