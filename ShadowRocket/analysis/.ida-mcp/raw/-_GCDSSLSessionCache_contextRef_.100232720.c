// -[GCDSSLSessionCache contextRef] @ 0x100232720 size=0x78
OpenSSLContext *__cdecl -[GCDSSLSessionCache contextRef](GCDSSLSessionCache *self, SEL a2)
{
  OpenSSLContext *v3; // x20
  ssl_ctx_st *v4; // x19
  __int64 v5; // x19

  v3 = (OpenSSLContext *)calloc(1u, 0x50u);
  v4 = -[GCDSSLSessionCache contextWithType:](self, "contextWithType:", 0);
  v3->var1 = v4;
  v3->var8 = (tls_impersonate_opts *)sub_10035F0B4(v4, 1);
  v5 = sub_10035A968(v4);
  v3->var0 = (ssl_st *)v5;
  sub_100230908(v3);
  sub_10035F014(v5, 1, v3);
  return v3;
}