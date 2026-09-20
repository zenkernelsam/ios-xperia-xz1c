// -[GCDSSLSessionCache serverContextRef] @ 0x100232798 size=0x54
OpenSSLContext *__cdecl -[GCDSSLSessionCache serverContextRef](GCDSSLSessionCache *self, SEL a2)
{
  OpenSSLContext *v3; // x20
  ssl_ctx_st *v4; // x0
  __int64 v5; // x0

  v3 = (OpenSSLContext *)calloc(1u, 0x50u);
  v4 = -[GCDSSLSessionCache contextWithType:](self, "contextWithType:", 1);
  v3->var1 = v4;
  v5 = sub_10035A968(v4);
  v3->var0 = (ssl_st *)v5;
  sub_10035F014(v5, 1, v3);
  return v3;
}