// -[DLWDispatchUDPSocket createSocket] @ 0x100021d5c size=0x1b4
bool __cdecl -[DLWDispatchUDPSocket createSocket](DLWDispatchUDPSocket *self, SEL a2)
{
  DLWDispatchUDPSocketDelegate *v3; // x21
  void *v4; // x19
  const sockaddr *v5; // x22
  int v6; // w0
  int v7; // w21
  int v8; // w0
  bool v9; // w22
  NSData *v10; // x23
  socklen_t v12; // [xsp+14h] [xbp-5Ch] BYREF
  sockaddr v13; // [xsp+18h] [xbp-58h] BYREF
  __int64 v14; // [xsp+28h] [xbp-48h]
  int v15; // [xsp+30h] [xbp-40h]
  int v16; // [xsp+38h] [xbp-38h] BYREF
  int v17; // [xsp+3Ch] [xbp-34h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket delegate](self, "delegate"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocketDelegate nextAddress](v3, "nextAddress"));
  objc_release(v3);
  v5 = (const sockaddr *)objc_msgSend(objc_retainAutorelease(v4), "bytes");
  v6 = socket(v5->sa_family, 2, 0);
  if ( v6 == -1 )
    goto LABEL_9;
  v7 = v6;
  if ( fcntl(v6, 4, 4) == -1
    || (v17 = 1, setsockopt(v7, 0xFFFF, 4, &v17, 4u) == -1)
    || (v16 = 1, setsockopt(v7, 0xFFFF, 4130, &v16, 4u) == -1)
    || connect(v7, v5, v5->sa_len) < 0 )
  {
    self->socketError = *__error();
    close(v7);
LABEL_9:
    v9 = 0;
    goto LABEL_10;
  }
  *(_QWORD *)&v13.sa_len = 0;
  *(_QWORD *)&v13.sa_data[6] = 0;
  v15 = 0;
  v14 = 0;
  v12 = 28;
  v8 = getsockname(v7, &v13, &v12);
  v9 = v8 != -1;
  if ( v8 == -1 )
  {
    self->socketError = *__error();
    close(v7);
  }
  else
  {
    -[DLWDispatchUDPSocket setRemoteAddress:](self, "setRemoteAddress:", v4);
    v10 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v13, v12));
    -[DLWDispatchUDPSocket setLocalAddress:](self, "setLocalAddress:", v10);
    objc_release(v10);
    self->socketFD = v7;
  }
LABEL_10:
  objc_release(v4);
  return v9;
}