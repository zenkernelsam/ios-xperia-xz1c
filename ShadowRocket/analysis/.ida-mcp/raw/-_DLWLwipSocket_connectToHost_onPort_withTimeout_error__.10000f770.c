// -[DLWLwipSocket connectToHost:onPort:withTimeout:error:] @ 0x10000f770 size=0x17c
bool __cdecl -[DLWLwipSocket connectToHost:onPort:withTimeout:error:](
        DLWLwipSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        double a5,
        id *a6)
{
  id v10; // x19
  void *v11; // x21
  _QWORD *v12; // x23
  __int64 v13; // x1
  char v14; // w20
  _QWORD v16[5]; // [xsp+0h] [xbp-E0h] BYREF
  id v17; // [xsp+28h] [xbp-B8h]
  __int64 *v18; // [xsp+30h] [xbp-B0h]
  __int64 *v19; // [xsp+38h] [xbp-A8h]
  double v20; // [xsp+40h] [xbp-A0h]
  unsigned __int16 v21; // [xsp+48h] [xbp-98h]
  __int64 v22; // [xsp+50h] [xbp-90h] BYREF
  __int64 *v23; // [xsp+58h] [xbp-88h]
  __int64 v24; // [xsp+60h] [xbp-80h]
  char v25; // [xsp+68h] [xbp-78h]
  __int64 v26; // [xsp+70h] [xbp-70h] BYREF
  __int64 *v27; // [xsp+78h] [xbp-68h]
  __int64 v28; // [xsp+80h] [xbp-60h]
  __int64 (__fastcall *v29)(); // [xsp+88h] [xbp-58h]
  __int64 (__fastcall *v30)(); // [xsp+90h] [xbp-50h]
  id v31; // [xsp+98h] [xbp-48h]

  v10 = objc_retain(a3);
  v26 = 0;
  v27 = &v26;
  v28 = 0x3032000000LL;
  v29 = sub_10000EA6C;
  v30 = sub_10000EA7C;
  v31 = 0;
  v22 = 0;
  v23 = &v22;
  v24 = 0x2020000000LL;
  v25 = 0;
  v16[0] = _NSConcreteStackBlock;
  v16[1] = 3254779904LL;
  v16[2] = sub_10000F910;
  v16[3] = &unk_100718A60;
  v16[4] = self;
  v18 = &v26;
  v11 = objc_retain(objc_msgSend(v10, "copy"));
  v21 = a4;
  v20 = a5;
  v17 = v11;
  v19 = &v22;
  v12 = objc_retainBlock(v16);
  if ( !(unsigned int)sub_1000B8268(v12, v13) )
  {
    dispatch_sync((dispatch_queue_t)self->socketQueue, v12);
    if ( !a6 )
      goto LABEL_4;
    goto LABEL_3;
  }
  ((void (__fastcall *)(_QWORD *))v12[2])(v12);
  if ( a6 )
LABEL_3:
    *a6 = objc_retainAutorelease((id)v27[5]);
LABEL_4:
  v14 = *((_BYTE *)v23 + 24);
  objc_release(v12);
  objc_release(v17);
  _Block_object_dispose(&v22, 8);
  _Block_object_dispose(&v26, 8);
  objc_release(v31);
  objc_release(v11);
  objc_release(v10);
  return v14;
}