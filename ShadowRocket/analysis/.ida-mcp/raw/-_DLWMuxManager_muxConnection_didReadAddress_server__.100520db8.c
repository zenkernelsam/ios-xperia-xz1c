// -[DLWMuxManager muxConnection:didReadAddress:server:] @ 0x100520db8
void __cdecl -[DLWMuxManager muxConnection:didReadAddress:server:](DLWMuxManager *self, SEL a2, id a3, id a4, id a5)
{
  __int64 v7; // x19
  id v8; // x0
  void *v9; // x21
  OS_dispatch_queue *v10; // x23
  __int64 v11; // x0
  int v12; // w0
  int v13; // w1
  int v14; // w2
  int v15; // w3
  int v16; // w4
  int v17; // w5
  int v18; // w6
  int v19; // w7
  int v20; // w0
  int v21; // w1
  int v22; // w2
  int v23; // w3
  int v24; // w4
  int v25; // w5
  int v26; // w6
  int v27; // w7
  __int64 v28; // x0
  __int64 v29; // x0
  __int64 v30; // [xsp+0h] [xbp-70h] BYREF
  __int64 v31; // [xsp+8h] [xbp-68h]
  __int64 v32; // [xsp+10h] [xbp-60h]
  void *v33; // [xsp+18h] [xbp-58h]
  id v34; // [xsp+20h] [xbp-50h]
  DLWMuxManager *v35; // [xsp+28h] [xbp-48h]
  id v36; // [xsp+30h] [xbp-40h]
  id v37; // [xsp+38h] [xbp-38h]

  v7 = sub_10000E164((int)self, (int)a2, a3);
  sub_10000E190();
  v8 = objc_retain(a5);
  v9 = v8;
  if ( v7 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxManager queue](self, "queue"));
    v30 = (__int64)_NSConcreteStackBlock;
    v31 = 3254779904LL;
    v32 = (__int64)sub_10000D8CC;
    v33 = &unk_1007188C0;
    v34 = (id)sub_10000E198();
    v35 = self;
    v36 = objc_retain(v9);
    v37 = (id)sub_10000E190();
    dispatch_async((dispatch_queue_t)v10, &v30);
    sub_10000E1C4(v11);
    objc_release(v37);
    v20 = sub_10000E1B0(
            v12,
            v13,
            v14,
            v15,
            v16,
            v17,
            v18,
            v19,
            v30,
            v31,
            v32,
            (__int64)v33,
            (__int64)v34,
            (__int64)v35,
            v36);
    v8 = (id)sub_10000E1A8(v20, v21, v22, v23, v24, v25, v26, v27, v30, v31, v32, (__int64)v33, v34);
  }
  v28 = sub_10000E16C(v8);
  v29 = sub_10000E1A0(v28);
  sub_10000E180(v29);
}
