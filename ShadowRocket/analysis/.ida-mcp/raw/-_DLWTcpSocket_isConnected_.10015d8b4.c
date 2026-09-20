// -[DLWTcpSocket isConnected] @ 0x10015d8b4
bool __cdecl -[DLWTcpSocket isConnected](DLWTcpSocket *self, SEL a2)
{
  int v3; // w0
  DLWMuxSocket *v4; // x0
  unsigned __int8 v5; // w19
  GCDAsyncSocket *v6; // x20
  GCDAsyncSocket *v7; // x0
  DLWMuxSocket *v8; // x19
  unsigned __int8 v9; // w20
  GCDAsyncSocket *v11; // x21
  GCDAsyncSocket *v12; // x22
  _QWORD v13[6]; // [xsp+0h] [xbp-70h] BYREF
  __int64 v14; // [xsp+30h] [xbp-40h] BYREF
  __int64 *v15; // [xsp+38h] [xbp-38h]
  __int64 v16; // [xsp+40h] [xbp-30h]
  char v17; // [xsp+48h] [xbp-28h]

  v3 = -[DLWTcpSocket type](self, "type");
  if ( v3 <= 2 )
  {
    if ( v3 == 1 )
      goto LABEL_9;
    if ( v3 != 2 )
    {
LABEL_14:
      v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
      if ( !v6 )
      {
        v5 = 0;
        goto LABEL_18;
      }
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
      goto LABEL_16;
    }
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
LABEL_13:
    v8 = v4;
    v9 = -[DLWMuxSocket isConnected](v4, "isConnected");
    objc_release(v8);
    return v9;
  }
  if ( v3 == 3 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    if ( !v6 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
      if ( v11 )
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
        v5 = -[GCDAsyncSocket isConnected](v12, "isConnected");
        objc_release(v12);
      }
      else
      {
        v5 = 0;
      }
      goto LABEL_17;
    }
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
LABEL_16:
    v11 = v7;
    v5 = -[GCDAsyncSocket isConnected](v7, "isConnected");
LABEL_17:
    objc_release(v11);
LABEL_18:
    objc_release(v6);
    return v5 & 1;
  }
  if ( v3 == 4 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    goto LABEL_13;
  }
  if ( v3 != 5 )
    goto LABEL_14;
LABEL_9:
  v14 = 0;
  v15 = &v14;
  v16 = 0x2020000000LL;
  v17 = 0;
  v13[0] = _NSConcreteStackBlock;
  v13[1] = 3254779904LL;
  v13[2] = sub_10015DAA0;
  v13[3] = &unk_100718970;
  v13[4] = self;
  v13[5] = &v14;
  -[DLWTcpSocket performBlock:](self, "performBlock:", v13);
  v5 = *((_BYTE *)v15 + 24);
  _Block_object_dispose(&v14, 8);
  return v5 & 1;
}
