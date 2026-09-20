// -[GCDAsyncSocket connectToHosts:onPort:viaInterface:withTimeout:error:] @ 0x100212e84
bool __cdecl -[GCDAsyncSocket connectToHosts:onPort:viaInterface:withTimeout:error:](
        GCDAsyncSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        unsigned int a5,
        double a6,
        id *a7)
{
  id v12; // x20
  _QWORD *v13; // x22
  char v14; // w19
  _QWORD v16[4]; // [xsp+0h] [xbp-F0h] BYREF
  id v17; // [xsp+20h] [xbp-D0h]
  GCDAsyncSocket *v18; // [xsp+28h] [xbp-C8h]
  __int64 *v19; // [xsp+30h] [xbp-C0h]
  __int64 *v20; // [xsp+38h] [xbp-B8h]
  double v21; // [xsp+40h] [xbp-B0h]
  unsigned int v22; // [xsp+48h] [xbp-A8h]
  unsigned __int16 v23; // [xsp+4Ch] [xbp-A4h]
  __int64 v24; // [xsp+50h] [xbp-A0h] BYREF
  __int64 *v25; // [xsp+58h] [xbp-98h]
  __int64 v26; // [xsp+60h] [xbp-90h]
  __int64 (__fastcall *v27)(); // [xsp+68h] [xbp-88h]
  __int64 (__fastcall *v28)(); // [xsp+70h] [xbp-80h]
  id v29; // [xsp+78h] [xbp-78h]
  __int64 v30; // [xsp+80h] [xbp-70h] BYREF
  __int64 *v31; // [xsp+88h] [xbp-68h]
  __int64 v32; // [xsp+90h] [xbp-60h]
  char v33; // [xsp+98h] [xbp-58h]

  v30 = 0;
  v31 = &v30;
  v32 = 0x2020000000LL;
  v33 = 0;
  v24 = 0;
  v25 = &v24;
  v26 = 0x3032000000LL;
  v27 = sub_10020F2B0;
  v28 = sub_10020F2C0;
  v29 = 0;
  v16[0] = _NSConcreteStackBlock;
  v16[1] = 3254779904LL;
  v16[2] = sub_100213020;
  v16[3] = &unk_100719698;
  v12 = objc_retain(objc_retain(a3));
  v17 = v12;
  v18 = self;
  v22 = a5;
  v23 = a4;
  v21 = a6;
  v19 = &v24;
  v20 = &v30;
  v13 = objc_retainBlock(v16);
  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    dispatch_sync((dispatch_queue_t)self->socketQueue, v13);
    if ( !a7 )
      goto LABEL_4;
    goto LABEL_3;
  }
  ((void (__fastcall *)(_QWORD *))v13[2])(v13);
  if ( a7 )
LABEL_3:
    *a7 = objc_retainAutorelease((id)v25[5]);
LABEL_4:
  v14 = *((_BYTE *)v31 + 24);
  objc_release(v13);
  objc_release(v17);
  _Block_object_dispose(&v24, 8);
  objc_release(v29);
  _Block_object_dispose(&v30, 8);
  objc_release(v12);
  return v14;
}
