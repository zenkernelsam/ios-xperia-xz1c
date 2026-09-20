// -[DLWTcpSocket isDisconnected] @ 0x10015dbf4
bool __cdecl -[DLWTcpSocket isDisconnected](DLWTcpSocket *self, SEL a2)
{
  int v3; // w0
  GCDAsyncSocket *v4; // x20
  GCDAsyncSocket *v5; // x0
  unsigned __int8 v6; // w19
  GCDAsyncSocket *v7; // x21
  GCDAsyncSocket *v9; // x22
  _QWORD v10[6]; // [xsp+0h] [xbp-A0h] BYREF
  _QWORD v11[6]; // [xsp+30h] [xbp-70h] BYREF
  __int64 v12; // [xsp+60h] [xbp-40h] BYREF
  __int64 *v13; // [xsp+68h] [xbp-38h]
  __int64 v14; // [xsp+70h] [xbp-30h]
  char v15; // [xsp+78h] [xbp-28h]

  v3 = -[DLWTcpSocket type](self, "type");
  if ( v3 <= 2 )
  {
    if ( v3 == 1 )
    {
      v12 = 0;
      v13 = &v12;
      v14 = 0x2020000000LL;
      v15 = 0;
      v11[0] = _NSConcreteStackBlock;
      v11[1] = 3254779904LL;
      v11[2] = sub_10015DE50;
      v11[3] = &unk_100718970;
      v11[4] = self;
      v11[5] = &v12;
      -[DLWTcpSocket performBlock:](self, "performBlock:", v11);
      goto LABEL_15;
    }
    if ( v3 != 2 )
    {
LABEL_16:
      v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
      if ( v4 )
      {
        v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
        goto LABEL_18;
      }
LABEL_20:
      v6 = 1;
      goto LABEL_21;
    }
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
    if ( !v4 )
      goto LABEL_20;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
LABEL_18:
    v7 = v5;
    v6 = -[GCDAsyncSocket isDisconnected](v5, "isDisconnected");
LABEL_19:
    objc_release(v7);
LABEL_21:
    objc_release(v4);
    return v6 & 1;
  }
  if ( v3 == 3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    if ( !v4 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
      if ( v7 )
      {
        v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
        v6 = -[GCDAsyncSocket isDisconnected](v9, "isDisconnected");
        objc_release(v9);
      }
      else
      {
        v6 = 1;
      }
      goto LABEL_19;
    }
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    goto LABEL_18;
  }
  if ( v3 == 4 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    if ( !v4 )
      goto LABEL_20;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    goto LABEL_18;
  }
  if ( v3 != 5 )
    goto LABEL_16;
  v12 = 0;
  v13 = &v12;
  v14 = 0x2020000000LL;
  v15 = 0;
  v10[0] = _NSConcreteStackBlock;
  v10[1] = 3254779904LL;
  v10[2] = sub_10015DE90;
  v10[3] = &unk_100718970;
  v10[4] = self;
  v10[5] = &v12;
  -[DLWTcpSocket performBlock:](self, "performBlock:", v10);
LABEL_15:
  v6 = *((_BYTE *)v13 + 24);
  _Block_object_dispose(&v12, 8);
  return v6 & 1;
}
