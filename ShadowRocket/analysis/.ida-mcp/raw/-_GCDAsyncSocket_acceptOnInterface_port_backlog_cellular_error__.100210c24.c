// -[GCDAsyncSocket acceptOnInterface:port:backlog:cellular:error:] @ 0x100210c24
bool __cdecl -[GCDAsyncSocket acceptOnInterface:port:backlog:cellular:error:](
        GCDAsyncSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        int a5,
        bool a6,
        id *a7)
{
  void *v12; // x21
  _QWORD *v13; // x26
  id v14; // x21
  _QWORD *v15; // x23
  _QWORD *v16; // x24
  char v17; // w22
  id v19; // [xsp+0h] [xbp-140h]
  _QWORD v20[5]; // [xsp+8h] [xbp-138h] BYREF
  id v21; // [xsp+30h] [xbp-110h]
  id v22; // [xsp+38h] [xbp-108h]
  __int64 *v23; // [xsp+40h] [xbp-100h]
  __int64 *v24; // [xsp+48h] [xbp-F8h]
  int v25; // [xsp+50h] [xbp-F0h]
  unsigned __int16 v26; // [xsp+54h] [xbp-ECh]
  bool v27; // [xsp+56h] [xbp-EAh]
  _QWORD v28[6]; // [xsp+58h] [xbp-E8h] BYREF
  __int64 v29; // [xsp+88h] [xbp-B8h] BYREF
  __int64 *v30; // [xsp+90h] [xbp-B0h]
  __int64 v31; // [xsp+98h] [xbp-A8h]
  __int64 (__fastcall *v32)(); // [xsp+A0h] [xbp-A0h]
  __int64 (__fastcall *v33)(); // [xsp+A8h] [xbp-98h]
  id v34; // [xsp+B0h] [xbp-90h]
  __int64 v35; // [xsp+B8h] [xbp-88h] BYREF
  __int64 *v36; // [xsp+C0h] [xbp-80h]
  __int64 v37; // [xsp+C8h] [xbp-78h]
  char v38; // [xsp+D0h] [xbp-70h]

  v19 = objc_retain(a3);
  v12 = objc_msgSend(v19, "copy");
  v35 = 0;
  v36 = &v35;
  v37 = 0x2020000000LL;
  v38 = 0;
  v29 = 0;
  v30 = &v29;
  v31 = 0x3032000000LL;
  v32 = sub_10020F2B0;
  v33 = sub_10020F2C0;
  v34 = 0;
  v28[0] = _NSConcreteStackBlock;
  v28[1] = 3254779904LL;
  v28[2] = sub_100210E3C;
  v28[3] = &unk_10071E1B8;
  v28[4] = self;
  v28[5] = &v29;
  v13 = objc_retainBlock(v28);
  v20[0] = _NSConcreteStackBlock;
  v20[1] = 3254779904LL;
  v20[2] = sub_1002110C8;
  v20[3] = &unk_10071E208;
  v20[4] = self;
  v23 = &v29;
  v14 = objc_retain(v12);
  v21 = v14;
  v26 = a4;
  v15 = objc_retain(v13);
  v25 = a5;
  v27 = a6;
  v22 = v15;
  v24 = &v35;
  v16 = objc_retainBlock(v20);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v16[2])(v16);
  else
    dispatch_sync((dispatch_queue_t)self->socketQueue, v16);
  v17 = *((_BYTE *)v36 + 24);
  if ( a7 && (v36[3] & 1) == 0 )
  {
    *a7 = objc_retainAutorelease((id)v30[5]);
    v17 = *((_BYTE *)v36 + 24);
  }
  objc_release(v16);
  objc_release(v22);
  objc_release(v21);
  objc_release(v15);
  _Block_object_dispose(&v29, 8);
  objc_release(v34);
  _Block_object_dispose(&v35, 8);
  objc_release(v14);
  objc_release(v19);
  return v17 & 1;
}
