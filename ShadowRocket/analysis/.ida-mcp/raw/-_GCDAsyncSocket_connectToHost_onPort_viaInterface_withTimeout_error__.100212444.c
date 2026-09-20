// -[GCDAsyncSocket connectToHost:onPort:viaInterface:withTimeout:error:] @ 0x100212444
bool __cdecl -[GCDAsyncSocket connectToHost:onPort:viaInterface:withTimeout:error:](
        GCDAsyncSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        unsigned int a5,
        double a6,
        id *a7)
{
  id v12; // x19
  void *v13; // x21
  _QWORD *v14; // x23
  char v15; // w20
  _QWORD v17[4]; // [xsp+0h] [xbp-100h] BYREF
  id v18; // [xsp+20h] [xbp-E0h]
  GCDAsyncSocket *v19; // [xsp+28h] [xbp-D8h]
  __int64 *v20; // [xsp+30h] [xbp-D0h]
  __int64 *v21; // [xsp+38h] [xbp-C8h]
  double v22; // [xsp+40h] [xbp-C0h]
  unsigned int v23; // [xsp+48h] [xbp-B8h]
  unsigned __int16 v24; // [xsp+4Ch] [xbp-B4h]
  __int64 v25; // [xsp+50h] [xbp-B0h] BYREF
  __int64 *v26; // [xsp+58h] [xbp-A8h]
  __int64 v27; // [xsp+60h] [xbp-A0h]
  __int64 (__fastcall *v28)(); // [xsp+68h] [xbp-98h]
  __int64 (__fastcall *v29)(); // [xsp+70h] [xbp-90h]
  id v30; // [xsp+78h] [xbp-88h]
  __int64 v31; // [xsp+80h] [xbp-80h] BYREF
  __int64 *v32; // [xsp+88h] [xbp-78h]
  __int64 v33; // [xsp+90h] [xbp-70h]
  char v34; // [xsp+98h] [xbp-68h]

  v12 = objc_retain(a3);
  v31 = 0;
  v32 = &v31;
  v33 = 0x2020000000LL;
  v34 = 0;
  v25 = 0;
  v26 = &v25;
  v27 = 0x3032000000LL;
  v28 = sub_10020F2B0;
  v29 = sub_10020F2C0;
  v30 = 0;
  v17[0] = _NSConcreteStackBlock;
  v17[1] = 3254779904LL;
  v17[2] = sub_1002125F8;
  v17[3] = &unk_100719698;
  v13 = objc_retain(objc_msgSend(v12, "copy"));
  v18 = v13;
  v19 = self;
  v23 = a5;
  v24 = a4;
  v22 = a6;
  v20 = &v25;
  v21 = &v31;
  v14 = objc_retainBlock(v17);
  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    dispatch_sync((dispatch_queue_t)self->socketQueue, v14);
    if ( !a7 )
      goto LABEL_4;
    goto LABEL_3;
  }
  ((void (__fastcall *)(_QWORD *))v14[2])(v14);
  if ( a7 )
LABEL_3:
    *a7 = objc_retainAutorelease((id)v26[5]);
LABEL_4:
  v15 = *((_BYTE *)v32 + 24);
  objc_release(v14);
  objc_release(v18);
  _Block_object_dispose(&v25, 8);
  objc_release(v30);
  _Block_object_dispose(&v31, 8);
  objc_release(v13);
  objc_release(v12);
  return v15;
}
