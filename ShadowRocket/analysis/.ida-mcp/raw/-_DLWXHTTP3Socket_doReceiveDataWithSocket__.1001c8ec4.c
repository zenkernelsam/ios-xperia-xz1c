// -[DLWXHTTP3Socket doReceiveDataWithSocket:] @ 0x1001c8ec4
void __cdecl -[DLWXHTTP3Socket doReceiveDataWithSocket:](DLWXHTTP3Socket *self, SEL a2, id a3)
{
  id v4; // x19
  char *v5; // x21
  __int64 path; // x22
  __int64 v7; // x23
  __int64 v8; // x0
  unsigned __int64 v9; // x25
  void *v10; // x0
  ngtcp2_conn *conn; // x24
  __int64 v12; // x0
  __int64 v13; // x24
  void *v14; // x0
  bool v15; // w28
  char *v16; // x2
  __int64 v17; // x1
  int v18; // w0
  DLWNetworkUsage *v19; // x26
  __int64 sslError; // x0
  NSString *v21; // x21
  char *v22; // x0
  __int64 v23; // [xsp+8h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v23 = 0;
  v5 = -[GCDAsyncSocketPreBuffer writeBuffer](self->readBuffer, "writeBuffer");
  path = ngtcp2_conn_get_path(self->conn);
  v7 = 0xFFFF;
  while ( 1 )
  {
    v8 = (__int64)objc_msgSend(v4, "recvBuffer:maxLength:", v5, v7);
    v9 = v8;
    if ( v8 < 1 )
      break;
    v10 = -[DLWXHTTP3Socket setLastIngressActive:](self, "setLastIngressActive:", CFAbsoluteTimeGetCurrent());
    conn = self->conn;
    v12 = ngtcp2_system_timestamp(v10);
    v13 = ngtcp2_conn_read_pkt_versioned(conn, path, 1, &v23, v5, v9, v12);
    v14 = objc_msgSend(v4, "bytesAvailable");
    v15 = (unsigned __int64)v14 <= v9;
    if ( (unsigned __int64)v14 > v9 )
    {
      v7 -= v9;
      v16 = (char *)objc_msgSend(v4, "bytesAvailable") - v9;
    }
    else
    {
      v16 = 0;
      v7 = 0;
    }
    objc_msgSend(v4, "setBytesAvailable:", v16);
    v19 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyInBytes:](v19, "proxyInBytes:", v9);
    objc_release(v19);
    v18 = v13;
    if ( (_DWORD)v13 )
      goto LABEL_16;
    if ( v15 )
      goto LABEL_14;
LABEL_11:
    if ( v18 )
      goto LABEL_14;
  }
  if ( v8 && *__error() != 35 )
  {
    v18 = *__error();
    goto LABEL_11;
  }
  objc_msgSend(v4, "setBytesAvailable:", 0);
  v18 = 0;
LABEL_14:
  if ( v18 )
  {
    v13 = 0;
LABEL_16:
    if ( (int)v13 > -223 )
    {
      if ( (_DWORD)v13 )
      {
        if ( (_DWORD)v13 == -222 )
          goto LABEL_27;
        goto LABEL_22;
      }
      v22 = strerror(v18);
    }
    else
    {
      if ( (unsigned int)(v13 + 224) < 2 )
      {
        if ( self->conn )
          -[DLWXHTTP3Socket sendCloseFrame](self, "sendCloseFrame");
        goto LABEL_27;
      }
      if ( (_DWORD)v13 == -232 )
      {
LABEL_27:
        v21 = objc_retainAutoreleasedReturnValue(
                +[NSString stringWithFormat:](
                  &OBJC_CLASS___NSString,
                  "stringWithFormat:",
                  CFSTR("ngtcp2_conn_read_pkt => %s"),
                  ngtcp2_strerror(v13)));
        -[DLWXHTTP3Socket reconnectWithReason:](self, "reconnectWithReason:", v21);
        objc_release(v21);
        goto LABEL_33;
      }
LABEL_22:
      sslError = (unsigned int)self->sslError;
      if ( (_DWORD)sslError )
      {
        -[DLWXHTTPSocket closeWithReason:](
          self,
          "closeWithReason:",
          CFSTR("cert verify error => %s"),
          SecureTransportErrorMessage(sslError, v17));
        goto LABEL_33;
      }
      v22 = (char *)ngtcp2_strerror(v13);
    }
    -[DLWXHTTPSocket closeWithReason:](self, "closeWithReason:", CFSTR("ngtcp2_conn_read_pkt => %s"), v22);
  }
  else
  {
    if ( (self->flags & 0x20) != 0 )
      -[DLWXHTTP3Socket notifyDidAdjustWindow](self, "notifyDidAdjustWindow");
    else
      -[DLWXHTTP3Socket flushEgress](self, "flushEgress");
    objc_msgSend(v4, "resumeReadSource");
  }
LABEL_33:
  objc_release(v4);
}
