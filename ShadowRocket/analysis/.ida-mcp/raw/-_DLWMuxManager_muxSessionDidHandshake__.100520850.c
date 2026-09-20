// -[DLWMuxManager muxSessionDidHandshake:] @ 0x100520850 size=0x90
void __cdecl -[DLWMuxManager muxSessionDidHandshake:](DLWMuxManager *self, SEL a2, id a3)
{
  __int64 v4; // x0
  OS_dispatch_queue *v5; // x0
  __int64 v6; // x0
  int v7; // w0
  int v8; // w1
  int v9; // w2
  int v10; // w3
  int v11; // w4
  int v12; // w5
  int v13; // w6
  int v14; // w7
  id v15; // [xsp+20h] [xbp-30h]

  v4 = sub_10000E164((int)self, (int)a2, a3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxManager queue](self, "queue"));
    v15 = (id)sub_10000E198();
    v6 = sub_10000E1B8();
    v7 = sub_10000E16C(v6);
    v4 = sub_10000E1A8(
           v7,
           v8,
           v9,
           v10,
           v11,
           v12,
           v13,
           v14,
           (__int64)_NSConcreteStackBlock,
           3254779904LL,
           (__int64)sub_10000CFC0,
           (__int64)&unk_1007186A0,
           v15);
  }
  sub_10000E180(v4);
}