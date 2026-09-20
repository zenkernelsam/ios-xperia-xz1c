// -[GCDAsyncSocket acceptOnUrl:error:] @ 0x10021174c
bool __cdecl -[GCDAsyncSocket acceptOnUrl:error:](GCDAsyncSocket *self, SEL a2, id a3, id *a4)
{
  id v6; // x20
  _QWORD *v7; // x22
  id v8; // x20
  _QWORD *v9; // x22
  _QWORD *v10; // x23
  char v11; // w21
  _QWORD v13[5]; // [xsp+8h] [xbp-118h] BYREF
  id v14; // [xsp+30h] [xbp-F0h]
  id v15; // [xsp+38h] [xbp-E8h]
  __int64 *v16; // [xsp+40h] [xbp-E0h]
  __int64 *v17; // [xsp+48h] [xbp-D8h]
  _QWORD v18[6]; // [xsp+50h] [xbp-D0h] BYREF
  __int64 v19; // [xsp+80h] [xbp-A0h] BYREF
  __int64 *v20; // [xsp+88h] [xbp-98h]
  __int64 v21; // [xsp+90h] [xbp-90h]
  __int64 (__fastcall *v22)(); // [xsp+98h] [xbp-88h]
  __int64 (__fastcall *v23)(); // [xsp+A0h] [xbp-80h]
  id v24; // [xsp+A8h] [xbp-78h]
  __int64 v25; // [xsp+B0h] [xbp-70h] BYREF
  __int64 *v26; // [xsp+B8h] [xbp-68h]
  __int64 v27; // [xsp+C0h] [xbp-60h]
  char v28; // [xsp+C8h] [xbp-58h]

  v6 = objc_retain(a3);
  v25 = 0;
  v26 = &v25;
  v27 = 0x2020000000LL;
  v28 = 0;
  v19 = 0;
  v20 = &v19;
  v21 = 0x3032000000LL;
  v22 = sub_10020F2B0;
  v23 = sub_10020F2C0;
  v24 = 0;
  v18[0] = _NSConcreteStackBlock;
  v18[1] = 3254779904LL;
  v18[2] = sub_100211934;
  v18[3] = &unk_10071E238;
  v18[4] = self;
  v18[5] = &v19;
  v7 = objc_retainBlock(v18);
  v13[0] = _NSConcreteStackBlock;
  v13[1] = 3254779904LL;
  v13[2] = sub_100211AD8;
  v13[3] = &unk_10071E268;
  v13[4] = self;
  v16 = &v19;
  v8 = objc_retain(v6);
  v14 = v8;
  v9 = objc_retain(v7);
  v15 = v9;
  v17 = &v25;
  v10 = objc_retainBlock(v13);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v10[2])(v10);
  else
    dispatch_sync((dispatch_queue_t)self->socketQueue, v10);
  v11 = *((_BYTE *)v26 + 24);
  if ( a4 && (v26[3] & 1) == 0 )
  {
    *a4 = objc_retainAutorelease((id)v20[5]);
    v11 = *((_BYTE *)v26 + 24);
  }
  objc_release(v10);
  objc_release(v15);
  objc_release(v14);
  objc_release(v9);
  _Block_object_dispose(&v19, 8);
  objc_release(v24);
  _Block_object_dispose(&v25, 8);
  objc_release(v8);
  return v11 & 1;
}
