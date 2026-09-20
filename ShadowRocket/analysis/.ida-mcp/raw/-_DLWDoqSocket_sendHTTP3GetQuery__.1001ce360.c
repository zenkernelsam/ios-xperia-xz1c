// -[DLWDoqSocket sendHTTP3GetQuery:] @ 0x1001ce360 size=0x368
bool __cdecl -[DLWDoqSocket sendHTTP3GetQuery:](DLWDoqSocket *self, SEL a2, signed __int64 a3)
{
  NSData *v4; // x19
  DLWDNSServer *v5; // x21
  id v6; // x24
  const char *v7; // x23
  DLWDNSServer *v8; // x24
  id v9; // x25
  id v10; // x26
  NSString *v11; // x21
  const char *v12; // x24
  h3_request_t *v13; // x23
  h3_request_t *h3head; // x8
  h3_request_t *v15; // x8
  __int64 v16; // x22
  h3_request_t *v17; // x9
  h3_request_t *var1; // x8
  h3_request_t *var0; // x10
  h3_request_t *v20; // x9
  NSString *v21; // x23

  v4 = objc_retain(self->currentWrite->buffer);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer authority](v5, "authority"));
  v7 = (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String");
  objc_release(v6);
  objc_release(v5);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer path](v8, "path"));
  v10 = objc_retainAutoreleasedReturnValue(-[NSData base64UrlEncodedString](v4, "base64UrlEncodedString"));
  v11 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@?dns=%@"), v9, v10));
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  v12 = -[NSString UTF8String](objc_retainAutorelease(v11), "UTF8String");
  strlen(v7);
  strlen(v12);
  v13 = (h3_request_t *)calloc(1u, 0x28u);
  -[NSData getBytes:length:](v4, "getBytes:length:", &v13->var5, 2);
  h3head = self->h3head;
  if ( h3head )
  {
    v13->var1 = h3head->var1;
    h3head->var1->var0 = v13;
    v15 = self->h3head;
  }
  else
  {
    self->h3head = v13;
    v15 = v13;
  }
  v15->var1 = v13;
  v13->var0 = 0;
  v16 = nghttp3_conn_submit_request(self->h3conn);
  if ( (_DWORD)v16 )
  {
    v17 = self->h3head;
    if ( !v17 )
      sub_100521D2C();
    var1 = v13->var1;
    if ( !var1 )
      sub_100521D04();
    if ( var1 == v13 )
    {
      self->h3head = 0;
    }
    else
    {
      var0 = v13->var0;
      if ( v13 == v17 )
      {
        var0->var1 = var1;
        self->h3head = var0;
      }
      else
      {
        var1->var0 = var0;
        v20 = v13->var0;
        if ( !v13->var0 )
          v20 = self->h3head;
        v20->var1 = var1;
      }
    }
    sub_1001CAC40(v13);
    v21 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("nghttp3_conn_submit_request returned error: %s"),
              ngtcp2_strerror(v16)));
    -[DLWDoqSocket closeWithReason:](self, "closeWithReason:", v21);
    objc_release(v21);
  }
  objc_release(v11);
  objc_release(v4);
  return (_DWORD)v16 == 0;
}