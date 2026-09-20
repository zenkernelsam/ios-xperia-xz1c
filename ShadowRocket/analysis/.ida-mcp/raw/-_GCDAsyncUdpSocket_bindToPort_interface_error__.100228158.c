// -[GCDAsyncUdpSocket bindToPort:interface:error:] @ 0x100228158
bool __cdecl -[GCDAsyncUdpSocket bindToPort:interface:error:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        unsigned __int16 a3,
        id a4,
        id *a5)
{
  id v8; // x20
  _QWORD *v9; // x22
  char v10; // w19
  _QWORD v12[5]; // [xsp+8h] [xbp-C8h] BYREF
  id v13; // [xsp+30h] [xbp-A0h]
  __int64 *v14; // [xsp+38h] [xbp-98h]
  __int64 *v15; // [xsp+40h] [xbp-90h]
  unsigned __int16 v16; // [xsp+48h] [xbp-88h]
  __int64 v17; // [xsp+50h] [xbp-80h] BYREF
  __int64 *v18; // [xsp+58h] [xbp-78h]
  __int64 v19; // [xsp+60h] [xbp-70h]
  __int64 (__fastcall *v20)(); // [xsp+68h] [xbp-68h]
  __int64 (__fastcall *v21)(); // [xsp+70h] [xbp-60h]
  id v22; // [xsp+78h] [xbp-58h]
  __int64 v23; // [xsp+80h] [xbp-50h] BYREF
  __int64 *v24; // [xsp+88h] [xbp-48h]
  __int64 v25; // [xsp+90h] [xbp-40h]
  char v26; // [xsp+98h] [xbp-38h]

  v23 = 0;
  v24 = &v23;
  v25 = 0x2020000000LL;
  v26 = 0;
  v17 = 0;
  v18 = &v17;
  v19 = 0x3032000000LL;
  v20 = sub_10022267C;
  v21 = sub_10022268C;
  v22 = 0;
  v12[0] = _NSConcreteStackBlock;
  v12[1] = 3254779904LL;
  v12[2] = sub_1002282DC;
  v12[3] = &unk_10071E568;
  v12[4] = self;
  v14 = &v17;
  v8 = objc_retain(objc_retain(a4));
  v16 = a3;
  v13 = v8;
  v15 = &v23;
  v9 = objc_retainBlock(v12);
  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    dispatch_sync((dispatch_queue_t)self->socketQueue, v9);
    if ( !a5 )
      goto LABEL_4;
    goto LABEL_3;
  }
  ((void (__fastcall *)(_QWORD *))v9[2])(v9);
  if ( a5 )
LABEL_3:
    *a5 = objc_retainAutorelease((id)v18[5]);
LABEL_4:
  v10 = *((_BYTE *)v24 + 24);
  objc_release(v9);
  objc_release(v13);
  _Block_object_dispose(&v17, 8);
  objc_release(v22);
  _Block_object_dispose(&v23, 8);
  objc_release(v8);
  return v10;
}
