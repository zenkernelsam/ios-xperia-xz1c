// -[GCDAsyncSocket connectToAddress:viaInterface:withTimeout:error:] @ 0x100213768
bool __cdecl -[GCDAsyncSocket connectToAddress:viaInterface:withTimeout:error:](
        GCDAsyncSocket *self,
        SEL a2,
        id a3,
        unsigned int a4,
        double a5,
        id *a6)
{
  id v10; // x19
  void *v11; // x21
  _QWORD *v12; // x23
  char v13; // w22
  _QWORD v15[4]; // [xsp+0h] [xbp-F0h] BYREF
  id v16; // [xsp+20h] [xbp-D0h]
  GCDAsyncSocket *v17; // [xsp+28h] [xbp-C8h]
  __int64 *v18; // [xsp+30h] [xbp-C0h]
  __int64 *v19; // [xsp+38h] [xbp-B8h]
  double v20; // [xsp+40h] [xbp-B0h]
  unsigned int v21; // [xsp+48h] [xbp-A8h]
  __int64 v22; // [xsp+50h] [xbp-A0h] BYREF
  __int64 *v23; // [xsp+58h] [xbp-98h]
  __int64 v24; // [xsp+60h] [xbp-90h]
  __int64 (__fastcall *v25)(); // [xsp+68h] [xbp-88h]
  __int64 (__fastcall *v26)(); // [xsp+70h] [xbp-80h]
  id v27; // [xsp+78h] [xbp-78h]
  __int64 v28; // [xsp+80h] [xbp-70h] BYREF
  __int64 *v29; // [xsp+88h] [xbp-68h]
  __int64 v30; // [xsp+90h] [xbp-60h]
  char v31; // [xsp+98h] [xbp-58h]

  v10 = objc_retain(a3);
  v28 = 0;
  v29 = &v28;
  v30 = 0x2020000000LL;
  v31 = 0;
  v22 = 0;
  v23 = &v22;
  v24 = 0x3032000000LL;
  v25 = sub_10020F2B0;
  v26 = sub_10020F2C0;
  v27 = 0;
  v15[0] = _NSConcreteStackBlock;
  v15[1] = 3254779904LL;
  v15[2] = sub_100213914;
  v15[3] = &unk_1007196C8;
  v11 = objc_retain(objc_msgSend(v10, "copy"));
  v16 = v11;
  v17 = self;
  v21 = a4;
  v20 = a5;
  v18 = &v22;
  v19 = &v28;
  v12 = objc_retainBlock(v15);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v12[2])(v12);
  else
    dispatch_sync((dispatch_queue_t)self->socketQueue, v12);
  v13 = *((_BYTE *)v29 + 24);
  if ( a6 && (v29[3] & 1) == 0 )
  {
    *a6 = objc_retainAutorelease((id)v23[5]);
    v13 = *((_BYTE *)v29 + 24);
  }
  objc_release(v12);
  objc_release(v16);
  _Block_object_dispose(&v22, 8);
  objc_release(v27);
  _Block_object_dispose(&v28, 8);
  objc_release(v11);
  objc_release(v10);
  return v13 & 1;
}
