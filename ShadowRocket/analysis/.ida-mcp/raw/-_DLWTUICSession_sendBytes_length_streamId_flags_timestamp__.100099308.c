// -[DLWTUICSession sendBytes:length:streamId:flags:timestamp:] @ 0x100099308 size=0x26c
// local variable allocation has failed, the output may be wrong!
signed __int64 __cdecl -[DLWTUICSession sendBytes:length:streamId:flags:timestamp:](
        DLWTUICSession *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        signed __int64 a5,
        unsigned int a6,
        unsigned __int64 a7)
{
  unsigned __int64 v10; // x10
  NSMutableData **p_address; // x24
  unsigned __int8 *buf; // x25
  __int64 v13; // x26
  char *v14; // x28
  unsigned __int64 v15; // x23
  ngtcp2_conn *conn; // x0
  __int64 v17; // x27
  signed __int64 v18; // x8
  DLWLogger *v19; // x19
  NSString *v20; // x21
  const void *v22; // [xsp+20h] [xbp-A0h]
  unsigned __int64 v23; // [xsp+28h] [xbp-98h]
  unsigned __int64 v24; // [xsp+30h] [xbp-90h]
  _QWORD v26[2]; // [xsp+40h] [xbp-80h] BYREF
  __int64 v27; // [xsp+50h] [xbp-70h] BYREF
  _QWORD v28[2]; // [xsp+58h] [xbp-68h] BYREF
  __int64 v29; // [xsp+68h] [xbp-58h] BYREF

  v10 = 0;
  v27 = 0;
  p_address = &self->super.super._address;
  buf = self->buf;
  v13 = *(_QWORD *)&a6;
  v22 = a3;
  v23 = a4;
LABEL_2:
  v14 = (char *)a3 + v10;
  v24 = v10;
  v15 = a4 - v10;
  while ( 1 )
  {
    v28[0] = v14;
    v28[1] = v15;
    v29 = 0;
    conn = self->conn;
    if ( (a6 & 0x80000000) != 0 )
    {
      v17 = ngtcp2_conn_writev_datagram_versioned(conn, 0, 1, &v27, buf, 1200, &v29, v13, a5, v28, 1, a7);
      if ( v29 )
      {
        p_address[26] = (NSMutableData *)((char *)p_address[26] + 1);
        -[DLWTUICSession setDatagramId:](self, "setDatagramId:", a5);
      }
    }
    else
    {
      v17 = ngtcp2_conn_writev_stream_versioned(conn, 0, 1, &v27, buf, 1200, &v29, v13, a5, v28, 1, a7);
      if ( v29 >= 1 )
        p_address[26] = (NSMutableData *)((char *)p_address[26] + v29);
    }
    if ( !v17 )
      return v17;
    if ( v17 >= 1 )
    {
      v26[0] = buf;
      v26[1] = v17;
      -[DLWTUICSession writeVecs:length:ecn:](self, "writeVecs:length:ecn:", v26, 1, (unsigned __int8)v27);
      v18 = v23;
      if ( !v29 )
        v18 = 0;
      if ( (a6 & 0x80000000) != 0 )
        return v18;
      else
        return (v29 & ~(v29 >> 63)) + v24;
    }
    if ( v17 != -230 )
    {
      self->lastError = v17;
      if ( byte_100804E10 == 1 )
      {
        v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v20 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v19,
          "log:format:",
          0,
          CFSTR("tuic session <%@> write stream => %lld error => %s"),
          v20,
          a5,
          ngtcp2_strerror(v17));
        objc_release(v20);
        objc_release(v19);
      }
      return v17;
    }
    if ( (a6 & 0x80000000) == 0 )
    {
      a4 = v23;
      v10 = v29 + v24;
      if ( v29 + v24 == v23 )
      {
        v13 = (unsigned int)v13 & 0xFFFFFFFE;
        a5 = -1;
        v10 = v23;
        a3 = v22;
      }
      else
      {
        if ( v10 + 1200 >= v23 )
          v13 = (unsigned int)v13 & 0xFFFFFFFE;
        else
          v13 = (unsigned int)v13;
        a3 = v22;
      }
      goto LABEL_2;
    }
  }
}