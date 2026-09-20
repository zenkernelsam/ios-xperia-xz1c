// -[DLWMuxSocket userData] @ 0x10004d544
id __cdecl -[DLWMuxSocket userData](DLWMuxSocket *self, SEL a2)
{
  _QWORD *v3; // x20
  __int64 v4; // x1
  id v5; // x19
  _QWORD v7[6]; // [xsp+0h] [xbp-70h] BYREF
  __int64 v8; // [xsp+30h] [xbp-40h] BYREF
  __int64 *v9; // [xsp+38h] [xbp-38h]
  __int64 v10; // [xsp+40h] [xbp-30h]
  __int64 (__fastcall *v11)(); // [xsp+48h] [xbp-28h]
  __int64 (__fastcall *v12)(); // [xsp+50h] [xbp-20h]
  id v13; // [xsp+58h] [xbp-18h]

  v8 = 0;
  v9 = &v8;
  v10 = 0x3032000000LL;
  v11 = sub_10004CD68;
  v12 = sub_10004CD78;
  v13 = 0;
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_10004D63C;
  v7[3] = &unk_100718970;
  v7[4] = self;
  v7[5] = &v8;
  v3 = objc_retainBlock(v7);
  if ( (unsigned int)sub_10000A884(v3, v4) )
    ((void (__fastcall *)(_QWORD *))v3[2])(v3);
  else
    dispatch_sync((dispatch_queue_t)self->socketQueue, v3);
  v5 = objc_retain((id)v9[5]);
  objc_release(v3);
  _Block_object_dispose(&v8, 8);
  objc_release(v13);
  return objc_autoreleaseReturnValue(v5);
}
