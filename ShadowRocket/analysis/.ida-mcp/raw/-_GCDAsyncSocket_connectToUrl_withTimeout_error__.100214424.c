// -[GCDAsyncSocket connectToUrl:withTimeout:error:] @ 0x100214424
bool __cdecl -[GCDAsyncSocket connectToUrl:withTimeout:error:](GCDAsyncSocket *self, SEL a2, id a3, double a4, id *a5)
{
  id v8; // x20
  _QWORD *v9; // x22
  char v10; // w21
  _QWORD v12[4]; // [xsp+8h] [xbp-D8h] BYREF
  id v13; // [xsp+28h] [xbp-B8h]
  GCDAsyncSocket *v14; // [xsp+30h] [xbp-B0h]
  __int64 *v15; // [xsp+38h] [xbp-A8h]
  __int64 *v16; // [xsp+40h] [xbp-A0h]
  double v17; // [xsp+48h] [xbp-98h]
  __int64 v18; // [xsp+50h] [xbp-90h] BYREF
  __int64 *v19; // [xsp+58h] [xbp-88h]
  __int64 v20; // [xsp+60h] [xbp-80h]
  __int64 (__fastcall *v21)(); // [xsp+68h] [xbp-78h]
  __int64 (__fastcall *v22)(); // [xsp+70h] [xbp-70h]
  id v23; // [xsp+78h] [xbp-68h]
  __int64 v24; // [xsp+80h] [xbp-60h] BYREF
  __int64 *v25; // [xsp+88h] [xbp-58h]
  __int64 v26; // [xsp+90h] [xbp-50h]
  char v27; // [xsp+98h] [xbp-48h]

  v24 = 0;
  v25 = &v24;
  v26 = 0x2020000000LL;
  v27 = 0;
  v18 = 0;
  v19 = &v18;
  v20 = 0x3032000000LL;
  v21 = sub_10020F2B0;
  v22 = sub_10020F2C0;
  v23 = 0;
  v12[0] = _NSConcreteStackBlock;
  v12[1] = 3254779904LL;
  v12[2] = sub_1002145B0;
  v12[3] = &unk_100718A90;
  v8 = objc_retain(objc_retain(a3));
  v13 = v8;
  v14 = self;
  v17 = a4;
  v15 = &v18;
  v16 = &v24;
  v9 = objc_retainBlock(v12);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v9[2])(v9);
  else
    dispatch_sync((dispatch_queue_t)self->socketQueue, v9);
  v10 = *((_BYTE *)v25 + 24);
  if ( a5 && (v25[3] & 1) == 0 )
  {
    *a5 = objc_retainAutorelease((id)v19[5]);
    v10 = *((_BYTE *)v25 + 24);
  }
  objc_release(v9);
  objc_release(v13);
  _Block_object_dispose(&v18, 8);
  objc_release(v23);
  _Block_object_dispose(&v24, 8);
  objc_release(v8);
  return v10 & 1;
}
