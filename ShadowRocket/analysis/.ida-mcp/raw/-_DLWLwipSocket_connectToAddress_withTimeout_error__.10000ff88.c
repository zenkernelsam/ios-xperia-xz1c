// -[DLWLwipSocket connectToAddress:withTimeout:error:] @ 0x10000ff88 size=0x174
bool __cdecl -[DLWLwipSocket connectToAddress:withTimeout:error:](
        DLWLwipSocket *self,
        SEL a2,
        id a3,
        double a4,
        id *a5)
{
  id v8; // x19
  void *v9; // x21
  _QWORD *v10; // x23
  __int64 v11; // x1
  char v12; // w20
  _QWORD v14[5]; // [xsp+8h] [xbp-D8h] BYREF
  id v15; // [xsp+30h] [xbp-B0h]
  __int64 *v16; // [xsp+38h] [xbp-A8h]
  __int64 *v17; // [xsp+40h] [xbp-A0h]
  double v18; // [xsp+48h] [xbp-98h]
  __int64 v19; // [xsp+50h] [xbp-90h] BYREF
  __int64 *v20; // [xsp+58h] [xbp-88h]
  __int64 v21; // [xsp+60h] [xbp-80h]
  char v22; // [xsp+68h] [xbp-78h]
  __int64 v23; // [xsp+70h] [xbp-70h] BYREF
  __int64 *v24; // [xsp+78h] [xbp-68h]
  __int64 v25; // [xsp+80h] [xbp-60h]
  __int64 (__fastcall *v26)(); // [xsp+88h] [xbp-58h]
  __int64 (__fastcall *v27)(); // [xsp+90h] [xbp-50h]
  id v28; // [xsp+98h] [xbp-48h]

  v8 = objc_retain(a3);
  v23 = 0;
  v24 = &v23;
  v25 = 0x3032000000LL;
  v26 = sub_10000EA6C;
  v27 = sub_10000EA7C;
  v28 = 0;
  v19 = 0;
  v20 = &v19;
  v21 = 0x2020000000LL;
  v22 = 0;
  v14[0] = _NSConcreteStackBlock;
  v14[1] = 3254779904LL;
  v14[2] = sub_100010120;
  v14[3] = &unk_100718A90;
  v14[4] = self;
  v16 = &v23;
  v9 = objc_retain(objc_msgSend(v8, "copy"));
  v18 = a4;
  v15 = v9;
  v17 = &v19;
  v10 = objc_retainBlock(v14);
  if ( !(unsigned int)sub_1000B8268(v10, v11) )
  {
    dispatch_sync((dispatch_queue_t)self->socketQueue, v10);
    if ( !a5 )
      goto LABEL_4;
    goto LABEL_3;
  }
  ((void (__fastcall *)(_QWORD *))v10[2])(v10);
  if ( a5 )
LABEL_3:
    *a5 = objc_retainAutorelease((id)v24[5]);
LABEL_4:
  v12 = *((_BYTE *)v20 + 24);
  objc_release(v10);
  objc_release(v15);
  _Block_object_dispose(&v19, 8);
  _Block_object_dispose(&v23, 8);
  objc_release(v28);
  objc_release(v9);
  objc_release(v8);
  return v12;
}