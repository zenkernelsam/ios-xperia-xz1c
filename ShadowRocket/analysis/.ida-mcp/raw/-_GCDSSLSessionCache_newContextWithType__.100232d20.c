// -[GCDSSLSessionCache newContextWithType:] @ 0x100232d20 size=0x8
// local variable allocation has failed, the output may be wrong!
ssl_ctx_st *__cdecl -[GCDSSLSessionCache newContextWithType:](GCDSSLSessionCache *self, SEL a2, bool a3)
{
  return -[GCDSSLSessionCache newContextWithType:tlsProfile:](self, "newContextWithType:tlsProfile:", a3, 0);
}