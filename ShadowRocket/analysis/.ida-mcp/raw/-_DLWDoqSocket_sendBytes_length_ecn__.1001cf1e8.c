// -[DLWDoqSocket sendBytes:length:ecn:] @ 0x1001cf1e8 size=0x218
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWDoqSocket sendBytes:length:ecn:](
        DLWDoqSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4,
        unsigned __int8 a5)
{
  DLWDNSServer *v8; // x22
  unsigned int v9; // w23
  NSData *v10; // x20
  DLWRelaySocket *v11; // x21
  DLWDNSServer *v12; // x22
  NSString *v13; // x23
  DLWDNSServer *v14; // x19
  bool v15; // w20
  ssize_t v16; // x0
  int *v17; // x0
  int v18; // w8
  DLWLogger *v19; // x21
  id v20; // x22
  msghdr v22; // [xsp+10h] [xbp-70h] BYREF
  _QWORD v23[2]; // [xsp+40h] [xbp-40h] BYREF

  v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer", a3, a4, a5));
  v9 = -[DLWDNSServer isInProxyPass](v8, "isInProxyPass");
  objc_release(v8);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3, a4));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket relay](self, "relay"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](v12, "host"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    -[DLWRelaySocket writePayload:host:port:](
      v11,
      "writePayload:host:port:",
      v10,
      v13,
      -[DLWDNSServer port](v14, "port"));
    objc_release(v14);
    objc_release(v13);
    objc_release(v12);
    objc_release(v11);
    objc_release(v10);
    return 1;
  }
  else
  {
    v23[0] = a3;
    v23[1] = a4;
    memset(&v22.msg_iovlen + 1, 0, 20);
    *(_OWORD *)&v22.msg_name = 0u;
    v22.msg_iov = (iovec *)v23;
    v22.msg_iovlen = 1;
    v16 = sendmsg(self->socketFD, &v22, 128);
    v15 = v16 != -1;
    if ( v16 == -1 )
    {
      v17 = __error();
      v18 = *v17;
      self->lastError = *v17;
      if ( v18 == 55 || v18 == 35 )
      {
        if ( byte_100804E10 == 1 )
        {
          v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v20 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
          -[DLWLogger log:format:](
            v19,
            "log:format:",
            3,
            CFSTR("dns over quic %@ sendmsg error => %s"),
            v20,
            strerror(self->lastError));
          objc_release(v20);
          objc_release(v19);
        }
        self->lastError = 0;
        self->flags &= ~8u;
        -[DLWDoqSocket updateFlushTimer](self, "updateFlushTimer");
        -[DLWDoqSocket resumeWriteSource](self, "resumeWriteSource");
      }
    }
  }
  return v15;
}