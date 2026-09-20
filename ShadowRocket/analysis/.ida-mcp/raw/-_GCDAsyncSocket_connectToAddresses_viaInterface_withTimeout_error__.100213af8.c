// -[GCDAsyncSocket connectToAddresses:viaInterface:withTimeout:error:] @ 0x100213af8
bool __cdecl -[GCDAsyncSocket connectToAddresses:viaInterface:withTimeout:error:](
        GCDAsyncSocket *self,
        SEL a2,
        id a3,
        unsigned int a4,
        double a5,
        id *a6)
{
  id v10; // x20
  _QWORD *v11; // x22
  char v12; // w19
  _QWORD v14[4]; // [xsp+0h] [xbp-E0h] BYREF
  id v15; // [xsp+20h] [xbp-C0h]
  GCDAsyncSocket *v16; // [xsp+28h] [xbp-B8h]
  __int64 *v17; // [xsp+30h] [xbp-B0h]
  __int64 *v18; // [xsp+38h] [xbp-A8h]
  double v19; // [xsp+40h] [xbp-A0h]
  unsigned int v20; // [xsp+48h] [xbp-98h]
  __int64 v21; // [xsp+50h] [xbp-90h] BYREF
  __int64 *v22; // [xsp+58h] [xbp-88h]
  __int64 v23; // [xsp+60h] [xbp-80h]
  __int64 (__fastcall *v24)(); // [xsp+68h] [xbp-78h]
  __int64 (__fastcall *v25)(); // [xsp+70h] [xbp-70h]
  id v26; // [xsp+78h] [xbp-68h]
  __int64 v27; // [xsp+80h] [xbp-60h] BYREF
  __int64 *v28; // [xsp+88h] [xbp-58h]
  __int64 v29; // [xsp+90h] [xbp-50h]
  char v30; // [xsp+98h] [xbp-48h]

  v27 = 0;
  v28 = &v27;
  v29 = 0x2020000000LL;
  v30 = 0;
  v21 = 0;
  v22 = &v21;
  v23 = 0x3032000000LL;
  v24 = sub_10020F2B0;
  v25 = sub_10020F2C0;
  v26 = 0;
  v14[0] = _NSConcreteStackBlock;
  v14[1] = 3254779904LL;
  v14[2] = sub_100213C84;
  v14[3] = &unk_1007196C8;
  v10 = objc_retain(objc_retain(a3));
  v15 = v10;
  v16 = self;
  v20 = a4;
  v19 = a5;
  v17 = &v21;
  v18 = &v27;
  v11 = objc_retainBlock(v14);
  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    dispatch_sync((dispatch_queue_t)self->socketQueue, v11);
    if ( !a6 )
      goto LABEL_4;
    goto LABEL_3;
  }
  ((void (__fastcall *)(_QWORD *))v11[2])(v11);
  if ( a6 )
LABEL_3:
    *a6 = objc_retainAutorelease((id)v22[5]);
LABEL_4:
  v12 = *((_BYTE *)v28 + 24);
  objc_release(v11);
  objc_release(v15);
  _Block_object_dispose(&v21, 8);
  objc_release(v26);
  _Block_object_dispose(&v27, 8);
  objc_release(v10);
  return v12;
}
