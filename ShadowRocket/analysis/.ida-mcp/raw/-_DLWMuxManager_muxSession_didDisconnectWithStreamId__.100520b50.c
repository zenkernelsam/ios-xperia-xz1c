// -[DLWMuxManager muxSession:didDisconnectWithStreamId:] @ 0x100520b50 size=0x8c
void __cdecl -[DLWMuxManager muxSession:didDisconnectWithStreamId:](
        DLWMuxManager *self,
        SEL a2,
        id a3,
        unsigned int a4)
{
  void *v4; // x21
  __int64 v5; // x0
  id v6; // x0
  int v7; // w1
  int v8; // w2
  int v9; // w3
  int v10; // w4
  int v11; // w5
  int v12; // w6
  int v13; // w7
  __int64 v14; // x0
  int v15; // w0
  int v16; // w1
  int v17; // w2
  int v18; // w3
  int v19; // w4
  int v20; // w5
  int v21; // w6
  int v22; // w7
  __int64 v23; // x0
  __int64 v24; // [xsp+0h] [xbp-60h]
  __int64 v25; // [xsp+0h] [xbp-60h]
  __int64 block; // [xsp+8h] [xbp-58h]
  id v27; // [xsp+30h] [xbp-30h]

  v5 = sub_10000E158((int)self, (int)a2, a3);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "queue"));
    v27 = (id)sub_10000E198();
    v14 = sub_10000E174((int)v27, v7, v8, v9, v10, v11, v12, v13, v24, (char)_NSConcreteStackBlock);
    v15 = sub_10000E188(v14);
    v5 = sub_10000E1B0(
           v15,
           v16,
           v17,
           v18,
           v19,
           v20,
           v21,
           v22,
           v25,
           block,
           3254779904LL,
           (__int64)sub_10000D144,
           (__int64)&unk_100718860,
           (__int64)v4,
           v27);
  }
  v23 = sub_10000E180(v5);
  sub_10000E148(v23);
}