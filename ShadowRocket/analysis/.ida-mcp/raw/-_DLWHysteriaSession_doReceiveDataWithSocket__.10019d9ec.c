// -[DLWHysteriaSession doReceiveDataWithSocket:] @ 0x10019d9ec size=0x3cc
void __cdecl -[DLWHysteriaSession doReceiveDataWithSocket:](DLWHysteriaSession *self, SEL a2, id a3)
{
  id v4; // x19
  char *v5; // x22
  __int64 v6; // x21
  __int64 v7; // x24
  __int64 v8; // x0
  unsigned __int64 v9; // x25
  unsigned int flags; // w8
  unsigned __int64 v11; // x23
  __int64 v12; // x27
  int *v13; // x0
  int *v14; // x0
  __CFString *v15; // x28
  ngtcp2_conn *conn; // x21
  __int64 v17; // x0
  void *v18; // x0
  bool v19; // w23
  char *v20; // x2
  NSString *v21; // x0
  DLWNetworkUsage *v22; // x26
  __int64 ccerr; // x0
  unsigned int *v24; // x22
  const char *v25; // x23
  DLWLogger *v26; // x25
  NSString *v27; // x24
  __int64 path; // [xsp+38h] [xbp-68h]
  __int64 v29; // [xsp+48h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v29 = 0;
  -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](
    self->readBuffer,
    "ensureCapacityForWrite:",
    objc_msgSend(v4, "bytesAvailable"));
  v5 = -[GCDAsyncSocketPreBuffer writeBuffer](self->readBuffer, "writeBuffer");
  path = ngtcp2_conn_get_path(self->conn);
  v6 = 0;
  v7 = 0xFFFF;
  while ( 1 )
  {
    v8 = (__int64)objc_msgSend(v4, "recvBuffer:maxLength:", v5, v7);
    v9 = v8;
    if ( v8 >= 1 )
      break;
    v13 = __error();
    if ( !v9 || *v13 == 35 )
    {
      objc_msgSend(v4, "setBytesAvailable:", 0);
      goto LABEL_35;
    }
    v14 = __error();
    v15 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("recv error => %s"),
              strerror(*v14)));
LABEL_30:
    if ( v15 )
      goto LABEL_31;
  }
  flags = self->flags;
  if ( (flags & 0x40) != 0 )
    v11 = 13;
  else
    v11 = 0;
  if ( v8 > v11 )
  {
    if ( (flags & 0x10) != 0 )
    {
      v12 = (flags & 0x400) != 0 ? 8LL : 16LL;
      v8 = (__int64)-[DLWHysteriaSession obfsBytes:length:encoded:](
                      self,
                      "obfsBytes:length:encoded:",
                      &v5[v11],
                      v8 - v11,
                      0);
    }
    else
    {
      v12 = 0;
    }
    if ( v9 > v12 + v11 )
    {
      conn = self->conn;
      v17 = ngtcp2_system_timestamp(v8);
      v6 = ngtcp2_conn_read_pkt_versioned(conn, path, 1, &v29, &v5[v12 + v11], v9 - (v12 + v11), v17);
    }
  }
  v18 = objc_msgSend(v4, "bytesAvailable");
  v19 = (unsigned __int64)v18 <= v9;
  if ( (unsigned __int64)v18 > v9 )
  {
    v7 -= v9;
    v20 = (char *)objc_msgSend(v4, "bytesAvailable") - v9;
  }
  else
  {
    v20 = 0;
    v7 = 0;
  }
  objc_msgSend(v4, "setBytesAvailable:", v20);
  if ( (_DWORD)v6 )
  {
    if ( self->sslError )
      v21 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("cert verify error => %s"),
              SecureTransportErrorMessage());
    else
      v21 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("ngtcp2_conn_read_pkt => %s"),
              ngtcp2_strerror(v6));
    v15 = objc_retainAutoreleasedReturnValue(v21);
  }
  else if ( (self->flags & 0x100) != 0 )
  {
    v15 = CFSTR("handshake failed");
  }
  else
  {
    v15 = 0;
  }
  v22 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyInBytes:](v22, "proxyInBytes:", v9);
  objc_release(v22);
  if ( !v19 )
    goto LABEL_30;
LABEL_31:
  if ( v15 )
  {
    ccerr = ngtcp2_conn_get_ccerr(self->conn);
    v24 = (unsigned int *)ccerr;
    if ( *(_QWORD *)(ccerr + 32) )
      v25 = *(const char **)(ccerr + 24);
    else
      v25 = "";
    if ( byte_100804E10 == 1 )
    {
      v26 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v27 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v26,
        "log:format:",
        3,
        CFSTR("hysteria session <%@> bidi => %llu type => %d error_code => %lld frame_type => %llu reason => %.*s"),
        v27,
        ngtcp2_conn_get_streams_bidi_left(self->conn),
        *v24,
        *((_QWORD *)v24 + 1),
        *((_QWORD *)v24 + 2),
        *((_QWORD *)v24 + 4),
        v25);
      objc_release(v27);
      objc_release(v26);
    }
    if ( (unsigned int)(v6 + 224) < 2 )
    {
      if ( self->conn )
        -[DLWHysteriaSession sendCloseFrame](self, "sendCloseFrame");
    }
    else if ( (_DWORD)v6 != -222 && (_DWORD)v6 != -232 )
    {
      -[DLWHysteriaSession closeWithReason:](self, "closeWithReason:", v15);
LABEL_49:
      objc_release(v15);
      goto LABEL_50;
    }
    -[DLWHysteriaSession reconnectWithReason:](self, "reconnectWithReason:", v15);
    goto LABEL_49;
  }
LABEL_35:
  if ( (self->flags & 0x20000) != 0 )
    -[DLWHysteriaSession notifyDidAdjustWindow](self, "notifyDidAdjustWindow");
  else
    -[DLWHysteriaSession flushEgress](self, "flushEgress");
  objc_msgSend(v4, "resumeReadSource");
LABEL_50:
  objc_release(v4);
}