// -[GCDSSLSessionCache newQUICContext] @ 0x100232da8 size=0x8
ssl_ctx_st *__cdecl -[GCDSSLSessionCache newQUICContext](GCDSSLSessionCache *self, SEL a2)
{
  return -[GCDSSLSessionCache newQUICContextWithTLSProfile:](self, "newQUICContextWithTLSProfile:", 0);
}