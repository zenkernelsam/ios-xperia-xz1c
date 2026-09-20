// -[GCDSSLSessionCache contextWithType:] @ 0x1002327ec size=0x8
// local variable allocation has failed, the output may be wrong!
ssl_ctx_st *__cdecl -[GCDSSLSessionCache contextWithType:](GCDSSLSessionCache *self, SEL a2, bool a3)
{
  return -[GCDSSLSessionCache contextWithType:tlsProfile:](self, "contextWithType:tlsProfile:", a3, 0);
}