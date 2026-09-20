// -[GCDSSLSessionCache newContextWithType:tlsProfile:] @ 0x100232d28 size=0x80
ssl_ctx_st *__cdecl -[GCDSSLSessionCache newContextWithType:tlsProfile:](
        GCDSSLSessionCache *self,
        SEL a2,
        bool a3,
        id a4)
{
  _BOOL4 v4; // w21
  id v6; // x20
  ssl_ctx_st *v7; // x21

  v4 = a3;
  v6 = objc_retain(a4);
  os_unfair_lock_lock(&self->_lock);
  if ( v4 )
  {
    v7 = (ssl_ctx_st *)sub_1002328D8();
  }
  else
  {
    v7 = (ssl_ctx_st *)sub_100232984();
    sub_1002329D8(v7, -[GCDSSLSessionCache resolvedTLSProfileOpts:](self, "resolvedTLSProfileOpts:", v6));
  }
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v6);
  return v7;
}