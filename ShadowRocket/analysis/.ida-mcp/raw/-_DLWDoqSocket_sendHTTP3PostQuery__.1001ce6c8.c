// -[DLWDoqSocket sendHTTP3PostQuery:] @ 0x1001ce6c8 size=0x378
bool __cdecl -[DLWDoqSocket sendHTTP3PostQuery:](DLWDoqSocket *self, SEL a2, signed __int64 a3)
{
  NSData *v4; // x21
  __int64 v5; // x28
  DLWDNSServer *v6; // x23
  id v7; // x24
  const char *v8; // x22
  DLWDNSServer *v9; // x23
  id v10; // x24
  const char *v11; // x25
  h3_request_t *v12; // x22
  NSData *v13; // x21
  h3_request_t *h3head; // x8
  h3_request_t *v15; // x8
  __int64 v16; // x20
  h3_request_t *v17; // x9
  h3_request_t *var1; // x8
  h3_request_t *var0; // x10
  h3_request_t *v20; // x9
  NSString *v21; // x22
  __int64 v23; // [xsp+30h] [xbp-160h]
  __int64 v24; // [xsp+58h] [xbp-138h]
  const char *v25; // [xsp+68h] [xbp-128h]
  size_t v26; // [xsp+78h] [xbp-118h]
  __int64 v27; // [xsp+80h] [xbp-110h]
  size_t v28; // [xsp+A0h] [xbp-F0h]
  __int64 v29; // [xsp+A8h] [xbp-E8h]
  __int64 v30; // [xsp+D0h] [xbp-C0h]
  __int64 v31; // [xsp+F8h] [xbp-98h]
  __int64 v32; // [xsp+120h] [xbp-70h]
  char __str[8]; // [xsp+128h] [xbp-68h] BYREF

  v4 = objc_retain(self->currentWrite->buffer);
  v5 = snprintf(__str, 8u, "%zd", -[NSData length](v4, "length"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer authority](v6, "authority"));
  v8 = (const char *)objc_msgSend(objc_retainAutorelease(v7), "UTF8String");
  objc_release(v7);
  objc_release(v6);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer path](v9, "path"));
  v11 = (const char *)objc_msgSend(objc_retainAutorelease(v10), "UTF8String");
  objc_release(v10);
  objc_release(v9);
  LOBYTE(v23) = 6;
  LOBYTE(v24) = 6;
  v25 = v8;
  v26 = strlen(v8);
  LOBYTE(v27) = 2;
  v28 = strlen(v11);
  LOBYTE(v29) = 2;
  LOBYTE(v30) = 6;
  LOBYTE(v31) = 6;
  LOBYTE(v32) = 2;
  v12 = (h3_request_t *)calloc(1u, 0x28u);
  -[NSData getBytes:length:](v4, "getBytes:length:", &v12->var5, 2);
  v13 = objc_retain(v4);
  v12->var7 = (__CFData *)v13;
  h3head = self->h3head;
  if ( h3head )
  {
    v12->var1 = h3head->var1;
    h3head->var1->var0 = v12;
    v15 = self->h3head;
  }
  else
  {
    self->h3head = v12;
    v15 = v12;
  }
  v15->var1 = v12;
  v12->var0 = 0;
  v16 = nghttp3_conn_submit_request(self->h3conn);
  if ( (_DWORD)v16 )
  {
    v17 = self->h3head;
    if ( !v17 )
      sub_100521D7C();
    var1 = v12->var1;
    if ( !var1 )
      sub_100521D54();
    if ( var1 == v12 )
    {
      self->h3head = 0;
    }
    else
    {
      var0 = v12->var0;
      if ( v12 == v17 )
      {
        var0->var1 = var1;
        self->h3head = var0;
      }
      else
      {
        var1->var0 = var0;
        v20 = v12->var0;
        if ( !v12->var0 )
          v20 = self->h3head;
        v20->var1 = var1;
      }
    }
    sub_1001CAC40(v12);
    v21 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("nghttp3_conn_submit_request returned error: %s"),
              ngtcp2_strerror(v16),
              sub_1001CEA40,
              ":method",
              "POST",
              7,
              4,
              v23,
              ":scheme",
              "https",
              7,
              5,
              v24,
              ":authority",
              v25,
              10,
              v26,
              v27,
              ":path",
              v11,
              5,
              v28,
              v29,
              "accept",
              "application/dns-message",
              6,
              23,
              v30,
              "content-type",
              "application/dns-message",
              12,
              23,
              v31,
              "content-length",
              __str,
              14,
              v5,
              v32));
    -[DLWDoqSocket closeWithReason:](self, "closeWithReason:", v21);
    objc_release(v21);
  }
  objc_release(v13);
  return (_DWORD)v16 == 0;
}