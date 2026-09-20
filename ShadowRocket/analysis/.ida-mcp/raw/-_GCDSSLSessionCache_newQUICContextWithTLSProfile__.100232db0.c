// -[GCDSSLSessionCache newQUICContextWithTLSProfile:] @ 0x100232db0 size=0x40
ssl_ctx_st *__cdecl -[GCDSSLSessionCache newQUICContextWithTLSProfile:](GCDSSLSessionCache *self, SEL a2, id a3)
{
  ssl_ctx_st *v3; // x0
  ssl_ctx_st *v4; // x19

  v3 = -[GCDSSLSessionCache newContextWithType:tlsProfile:](self, "newContextWithType:tlsProfile:", 0, a3);
  v4 = v3;
  if ( v3 )
  {
    sub_10035E214(v3);
    sub_10035E290(v4);
  }
  return v4;
}