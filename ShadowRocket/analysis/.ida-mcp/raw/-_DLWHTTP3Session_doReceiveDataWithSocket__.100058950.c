// -[DLWHTTP3Session doReceiveDataWithSocket:] @ 0x100058950 size=0x288
void __cdecl -[DLWHTTP3Session doReceiveDataWithSocket:](DLWHTTP3Session *self, SEL a2, id a3)
{
  id v4; // x19
  char *v5; // x21
  __int64 path; // x22
  __int64 v7; // x23
  __int64 v8; // x0
  unsigned __int64 v9; // x25
  ngtcp2_conn *conn; // x24
  __int64 v11; // x0
  __int64 v12; // x24
  void *v13; // x0
  bool v14; // w28
  char *v15; // x2
  int v16; // w0
  DLWNetworkUsage *v17; // x26
  NSString *v18; // x21
  char *v19; // x0
  __int64 v20; // [xsp+8h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v20 = 0;
  v5 = -[GCDAsyncSocketPreBuffer writeBuffer](self->readBuffer, "writeBuffer");
  path = ngtcp2_conn_get_path(self->conn);
  v7 = 0xFFFF;
  while ( 1 )
  {
    v8 = (__int64)objc_msgSend(v4, "recvBuffer:maxLength:", v5, v7);
    v9 = v8;
    if ( v8 < 1 )
      break;
    conn = self->conn;
    v11 = ngtcp2_system_timestamp();
    v12 = ngtcp2_conn_read_pkt_versioned(conn, path, 1, &v20, v5, v9, v11);
    v13 = objc_msgSend(v4, "bytesAvailable");
    v14 = (unsigned __int64)v13 <= v9;
    if ( (unsigned __int64)v13 > v9 )
    {
      v7 -= v9;
      v15 = (char *)objc_msgSend(v4, "bytesAvailable") - v9;
    }
    else
    {
      v15 = 0;
      v7 = 0;
    }
    objc_msgSend(v4, "setBytesAvailable:", v15);
    v17 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyInBytes:](v17, "proxyInBytes:", v9);
    objc_release(v17);
    v16 = v12;
    if ( (_DWORD)v12 )
      goto LABEL_16;
    if ( v14 )
      goto LABEL_14;
LABEL_11:
    if ( v16 )
      goto LABEL_14;
  }
  if ( v8 && *__error() != 35 )
  {
    v16 = *__error();
    goto LABEL_11;
  }
  objc_msgSend(v4, "setBytesAvailable:", 0);
  v16 = 0;
LABEL_14:
  if ( v16 )
  {
    v12 = 0;
LABEL_16:
    if ( (int)v12 > -223 )
    {
      if ( (_DWORD)v12 )
      {
        if ( (_DWORD)v12 == -222 )
          goto LABEL_27;
        goto LABEL_22;
      }
      v19 = strerror(v16);
    }
    else
    {
      if ( (unsigned int)(v12 + 224) < 2 )
      {
        if ( self->conn )
          -[DLWHTTP3Session sendCloseFrame](self, "sendCloseFrame");
        goto LABEL_27;
      }
      if ( (_DWORD)v12 == -232 )
      {
LABEL_27:
        v18 = objc_retainAutoreleasedReturnValue(
                +[NSString stringWithFormat:](
                  &OBJC_CLASS___NSString,
                  "stringWithFormat:",
                  CFSTR("ngtcp2_conn_read_pkt => %s"),
                  ngtcp2_strerror(v12)));
        -[DLWHTTP3Session reconnectWithReason:](self, "reconnectWithReason:", v18);
        objc_release(v18);
        goto LABEL_33;
      }
LABEL_22:
      if ( self->sslError )
      {
        -[DLWHTTPSession closeWithReason:](
          self,
          "closeWithReason:",
          CFSTR("cert verify error => %s"),
          SecureTransportErrorMessage());
        goto LABEL_33;
      }
      v19 = (char *)ngtcp2_strerror(v12);
    }
    -[DLWHTTPSession closeWithReason:](self, "closeWithReason:", CFSTR("ngtcp2_conn_read_pkt => %s"), v19);
  }
  else
  {
    if ( (self->flags & 0x20) != 0 )
      -[DLWHTTP3Session notifyDidAdjustWindow](self, "notifyDidAdjustWindow");
    else
      -[DLWHTTP3Session flushEgress](self, "flushEgress");
    objc_msgSend(v4, "resumeReadSource");
  }
LABEL_33:
  objc_release(v4);
}