// -[GCDAsyncUdpSocket performMulticastRequest:forGroup:onInterface:error:] @ 0x100229428
bool __cdecl -[GCDAsyncUdpSocket performMulticastRequest:forGroup:onInterface:error:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        int a3,
        id a4,
        id a5,
        id *a6)
{
  id v10; // x21
  id v11; // x24
  id v12; // x20
  id v13; // x21
  _QWORD *v14; // x23
  char v15; // w19
  _QWORD v17[5]; // [xsp+0h] [xbp-E0h] BYREF
  id v18; // [xsp+28h] [xbp-B8h]
  id v19; // [xsp+30h] [xbp-B0h]
  __int64 *v20; // [xsp+38h] [xbp-A8h]
  __int64 *v21; // [xsp+40h] [xbp-A0h]
  int v22; // [xsp+48h] [xbp-98h]
  __int64 v23; // [xsp+50h] [xbp-90h] BYREF
  __int64 *v24; // [xsp+58h] [xbp-88h]
  __int64 v25; // [xsp+60h] [xbp-80h]
  __int64 (__fastcall *v26)(); // [xsp+68h] [xbp-78h]
  __int64 (__fastcall *v27)(); // [xsp+70h] [xbp-70h]
  id v28; // [xsp+78h] [xbp-68h]
  __int64 v29; // [xsp+80h] [xbp-60h] BYREF
  __int64 *v30; // [xsp+88h] [xbp-58h]
  __int64 v31; // [xsp+90h] [xbp-50h]
  char v32; // [xsp+98h] [xbp-48h]

  v10 = objc_retain(a4);
  v11 = objc_retain(a5);
  v29 = 0;
  v30 = &v29;
  v31 = 0x2020000000LL;
  v32 = 0;
  v23 = 0;
  v24 = &v23;
  v25 = 0x3032000000LL;
  v26 = sub_10022267C;
  v27 = sub_10022268C;
  v28 = 0;
  v17[0] = _NSConcreteStackBlock;
  v17[1] = 3254779904LL;
  v17[2] = sub_1002295EC;
  v17[3] = &unk_10071E5F8;
  v17[4] = self;
  v20 = &v23;
  v12 = objc_retain(v10);
  v18 = v12;
  v13 = objc_retain(v11);
  v22 = a3;
  v19 = v13;
  v21 = &v29;
  v14 = objc_retainBlock(v17);
  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    dispatch_sync((dispatch_queue_t)self->socketQueue, v14);
    if ( !a6 )
      goto LABEL_4;
    goto LABEL_3;
  }
  ((void (__fastcall *)(_QWORD *))v14[2])(v14);
  if ( a6 )
LABEL_3:
    *a6 = objc_retainAutorelease((id)v24[5]);
LABEL_4:
  v15 = *((_BYTE *)v30 + 24);
  objc_release(v14);
  objc_release(v19);
  objc_release(v18);
  _Block_object_dispose(&v23, 8);
  objc_release(v28);
  _Block_object_dispose(&v29, 8);
  objc_release(v13);
  objc_release(v12);
  return v15;
}
