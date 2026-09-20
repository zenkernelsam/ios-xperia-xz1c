// -[GCDAsyncUdpSocket connectToAddress:error:] @ 0x100228d58
bool __cdecl -[GCDAsyncUdpSocket connectToAddress:error:](GCDAsyncUdpSocket *self, SEL a2, id a3, id *a4)
{
  id v6; // x20
  _QWORD *v7; // x22
  char v8; // w19
  _QWORD v10[5]; // [xsp+0h] [xbp-B0h] BYREF
  id v11; // [xsp+28h] [xbp-88h]
  __int64 *v12; // [xsp+30h] [xbp-80h]
  __int64 *v13; // [xsp+38h] [xbp-78h]
  __int64 v14; // [xsp+40h] [xbp-70h] BYREF
  __int64 *v15; // [xsp+48h] [xbp-68h]
  __int64 v16; // [xsp+50h] [xbp-60h]
  __int64 (__fastcall *v17)(); // [xsp+58h] [xbp-58h]
  __int64 (__fastcall *v18)(); // [xsp+60h] [xbp-50h]
  id v19; // [xsp+68h] [xbp-48h]
  __int64 v20; // [xsp+70h] [xbp-40h] BYREF
  __int64 *v21; // [xsp+78h] [xbp-38h]
  __int64 v22; // [xsp+80h] [xbp-30h]
  char v23; // [xsp+88h] [xbp-28h]

  v20 = 0;
  v21 = &v20;
  v22 = 0x2020000000LL;
  v23 = 0;
  v14 = 0;
  v15 = &v14;
  v16 = 0x3032000000LL;
  v17 = sub_10022267C;
  v18 = sub_10022268C;
  v19 = 0;
  v10[0] = _NSConcreteStackBlock;
  v10[1] = 3254779904LL;
  v10[2] = sub_100228ECC;
  v10[3] = &unk_10071E598;
  v10[4] = self;
  v12 = &v14;
  v6 = objc_retain(objc_retain(a3));
  v11 = v6;
  v13 = &v20;
  v7 = objc_retainBlock(v10);
  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    dispatch_sync((dispatch_queue_t)self->socketQueue, v7);
    if ( !a4 )
      goto LABEL_4;
    goto LABEL_3;
  }
  ((void (__fastcall *)(_QWORD *))v7[2])(v7);
  if ( a4 )
LABEL_3:
    *a4 = objc_retainAutorelease((id)v15[5]);
LABEL_4:
  v8 = *((_BYTE *)v21 + 24);
  objc_release(v7);
  objc_release(v11);
  _Block_object_dispose(&v14, 8);
  objc_release(v19);
  _Block_object_dispose(&v20, 8);
  objc_release(v6);
  return v8;
}
