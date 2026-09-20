// -[DLWDoqSocket didReadWithCode:] @ 0x1001cc39c size=0x218
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDoqSocket didReadWithCode:](DLWDoqSocket *self, SEL a2, int a3)
{
  __int64 v3; // x20
  DLWLogger *v5; // x20
  id v6; // x21
  __int64 ccerr; // x0
  __int64 v8; // x21
  DLWLogger *v9; // x22
  id v10; // x23
  __int64 sslError; // x0
  __int64 v12; // x21
  NSString *v13; // x0
  NSString *v14; // x20
  __int64 v15; // [xsp+8h] [xbp-38h]

  v3 = *(_QWORD *)&a3;
  if ( a3 == -224 )
  {
    ccerr = ngtcp2_conn_get_ccerr(self->conn);
    if ( byte_100804E10 == 1 )
    {
      v8 = ccerr;
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
      -[DLWLogger log:format:](
        v9,
        "log:format:",
        3,
        CFSTR("dns over quic %@ upgrade draining connection error_code => %llu"),
        v10,
        *(_QWORD *)(v8 + 8));
      objc_release(v10);
      objc_release(v9);
    }
    if ( -[DLWDNSBaseSocket keepAlive](self, "keepAlive") )
    {
      -[DLWDoqSocket maybeUpgrade](self, "maybeUpgrade");
      return;
    }
    goto LABEL_12;
  }
  if ( a3 != -222 )
  {
    if ( !a3 )
    {
      -[DLWDoqSocket flushEgress](self, "flushEgress");
      -[DLWDoqSocket resumeReadSource](self, "resumeReadSource");
      return;
    }
LABEL_12:
    sslError = (unsigned int)self->sslError;
    if ( (_DWORD)sslError )
    {
      v12 = SecureTransportErrorMessage(sslError, a2);
      v13 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("ngtcp2_conn_read_pkt returned error => %s ssl error => %s"),
              ngtcp2_strerror(v3),
              v12);
    }
    else
    {
      v13 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("ngtcp2_conn_read_pkt returned error: %s"),
              ngtcp2_strerror(v3),
              v15);
    }
    v14 = objc_retainAutoreleasedReturnValue(v13);
    -[DLWDoqSocket closeWithReason:](self, "closeWithReason:", v14);
    objc_release(v14);
    return;
  }
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("dns over quic %@ switching quic version"), v6);
    objc_release(v6);
    objc_release(v5);
  }
  -[DLWDoqSocket reconnect](self, "reconnect");
}