// -[DLWTUICSession doReceiveDataWithSocket:] @ 0x100096d84 size=0x290
void __cdecl -[DLWTUICSession doReceiveDataWithSocket:](DLWTUICSession *self, SEL a2, id a3)
{
  id v4; // x19
  char *v5; // x21
  __int64 v6; // x23
  __int64 v7; // x24
  __int64 v8; // x0
  unsigned __int64 v9; // x28
  ngtcp2_conn *conn; // x23
  __int64 v11; // x0
  void *v12; // x0
  bool v13; // w22
  char *v14; // x2
  int *v15; // x0
  NSString *v16; // x25
  NSString *v17; // x0
  DLWNetworkUsage *v18; // x26
  unsigned int flags; // w8
  __int64 path; // [xsp+10h] [xbp-60h]
  __int64 v21; // [xsp+18h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v21 = 0;
  v5 = -[GCDAsyncSocketPreBuffer writeBuffer](self->readBuffer, "writeBuffer");
  path = ngtcp2_conn_get_path(self->conn);
  LODWORD(v6) = 0;
  v7 = 0xFFFF;
  while ( 1 )
  {
    v8 = (__int64)objc_msgSend(v4, "recvBuffer:maxLength:", v5, v7);
    v9 = v8;
    if ( v8 >= 1 )
      break;
    if ( !v8 || *__error() == 35 )
    {
      objc_msgSend(v4, "setBytesAvailable:", 0);
      goto LABEL_23;
    }
    v15 = __error();
    v16 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("recv error => %s"),
              strerror(*v15)));
LABEL_16:
    if ( v16 )
      goto LABEL_17;
  }
  conn = self->conn;
  v11 = ngtcp2_system_timestamp(v8);
  v6 = ngtcp2_conn_read_pkt_versioned(conn, path, 1, &v21, v5, v9, v11);
  v12 = objc_msgSend(v4, "bytesAvailable");
  v13 = (unsigned __int64)v12 <= v9;
  if ( (unsigned __int64)v12 > v9 )
  {
    v7 -= v9;
    v14 = (char *)objc_msgSend(v4, "bytesAvailable") - v9;
  }
  else
  {
    v14 = 0;
    v7 = 0;
  }
  objc_msgSend(v4, "setBytesAvailable:", v14);
  if ( (_DWORD)v6 )
  {
    if ( self->sslError )
      v17 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("cert verify error => %s"),
              SecureTransportErrorMessage());
    else
      v17 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("ngtcp2_conn_read_pkt => %s"),
              ngtcp2_strerror(v6));
    v16 = objc_retainAutoreleasedReturnValue(v17);
  }
  else
  {
    v16 = 0;
  }
  v18 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyInBytes:](v18, "proxyInBytes:", v9);
  objc_release(v18);
  if ( !v13 )
    goto LABEL_16;
LABEL_17:
  if ( v16 )
  {
    if ( (unsigned int)(v6 + 224) < 2 )
    {
      if ( self->conn )
        -[DLWTUICSession sendCloseFrame](self, "sendCloseFrame");
    }
    else if ( (_DWORD)v6 != -222 && (_DWORD)v6 != -232 )
    {
      -[DLWTUICSession closeWithReason:](self, "closeWithReason:", v16);
LABEL_32:
      objc_release(v16);
      goto LABEL_33;
    }
    -[DLWTUICSession reconnectWithReason:](self, "reconnectWithReason:", v16);
    goto LABEL_32;
  }
LABEL_23:
  flags = self->flags;
  if ( (flags & 0x4000) != 0 )
  {
    -[DLWTUICSession retryAuthenticate](self, "retryAuthenticate");
  }
  else if ( (flags & 0x200) != 0 )
  {
    -[DLWTUICSession notifyDidAdjustWindow](self, "notifyDidAdjustWindow");
  }
  else
  {
    -[DLWTUICSession flushEgress](self, "flushEgress");
  }
  objc_msgSend(v4, "resumeReadSource");
LABEL_33:
  objc_release(v4);
}