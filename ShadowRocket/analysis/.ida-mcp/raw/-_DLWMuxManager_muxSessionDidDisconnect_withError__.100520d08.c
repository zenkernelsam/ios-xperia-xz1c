// -[DLWMuxManager muxSessionDidDisconnect:withError:] @ 0x100520d08 size=0xb0
void __cdecl -[DLWMuxManager muxSessionDidDisconnect:withError:](DLWMuxManager *self, SEL a2, id a3, id a4)
{
  void *v4; // x21
  void *v5; // x19
  void *v6; // x0
  id v7; // x0
  int v8; // w1
  int v9; // w2
  int v10; // w3
  int v11; // w4
  int v12; // w5
  int v13; // w6
  int v14; // w7
  __int64 v15; // x0
  __int64 v16; // x0
  __int64 v17; // x0
  __int64 v18; // [xsp+0h] [xbp-60h]
  id v19; // [xsp+28h] [xbp-38h]
  id v20; // [xsp+38h] [xbp-28h]

  v5 = (void *)sub_10000E158((int)self, (int)a2, a3);
  v6 = (void *)sub_10000E190();
  if ( v5 )
  {
    v6 = objc_msgSend(v5, "prepareDisconnect");
    if ( (_DWORD)v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "queue"));
      v19 = (id)sub_10000E198();
      v20 = (id)sub_10000E190();
      v15 = sub_10000E174((int)v20, v8, v9, v10, v11, v12, v13, v14, v18, (char)_NSConcreteStackBlock);
      sub_10000E188(v15);
      objc_release(v20);
      objc_release(v19);
    }
  }
  v16 = sub_10000E1A0(v6);
  v17 = sub_10000E180(v16);
  sub_10000E148(v17);
}