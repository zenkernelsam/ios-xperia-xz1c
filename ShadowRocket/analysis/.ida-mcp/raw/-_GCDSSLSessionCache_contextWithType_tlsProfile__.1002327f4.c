// -[GCDSSLSessionCache contextWithType:tlsProfile:] @ 0x1002327f4 size=0xe4
ssl_ctx_st *__cdecl -[GCDSSLSessionCache contextWithType:tlsProfile:](GCDSSLSessionCache *self, SEL a2, bool a3, id a4)
{
  _BOOL4 v4; // w21
  id v6; // x20
  ssl_ctx_st *server; // x21
  const tls_impersonate_opts *v8; // x23
  NSString *v9; // x22

  v4 = a3;
  v6 = objc_retain(a4);
  os_unfair_lock_lock(&self->_lock);
  if ( v4 )
  {
    server = self->server;
    if ( !server )
    {
      server = (ssl_ctx_st *)sub_1002328D8();
      self->server = server;
    }
  }
  else
  {
    v8 = -[GCDSSLSessionCache resolvedTLSProfileOpts:](self, "resolvedTLSProfileOpts:", v6);
    v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v8->var0));
    server = (ssl_ctx_st *)CFDictionaryGetValue(self->clientContexts, v9);
    if ( !server )
    {
      server = (ssl_ctx_st *)sub_100232984();
      sub_1002329D8(server, v8);
      CFDictionarySetValue(self->clientContexts, v9, server);
    }
    objc_release(v9);
  }
  sub_10035A478(server);
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v6);
  return server;
}