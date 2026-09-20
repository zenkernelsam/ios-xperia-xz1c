// -[DLWSSRBackend dealloc] @ 0x1001631b0 size=0x120
void __cdecl -[DLWSSRBackend dealloc](DLWSSRBackend *self, SEL a2)
{
  wa_shadowsocks_crypto_s *encryptor; // x0
  wa_shadowsocks_crypto_s *decryptor; // x0
  wa_shadowsocksr_ctx_s *ctx; // x0
  void **var1; // x9
  void **var0; // x9
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  encryptor = self->encryptor;
  if ( encryptor )
  {
    sub_1000EB3E0(encryptor, a2);
    self->encryptor = 0;
  }
  decryptor = self->decryptor;
  if ( decryptor )
  {
    sub_1000EB3E0(decryptor, a2);
    self->decryptor = 0;
  }
  ctx = self->ctx;
  if ( ctx )
  {
    var1 = (void **)ctx->var1;
    if ( var1 )
    {
      if ( *var1 )
      {
        free(*var1);
        *(_QWORD *)self->ctx->var1 = 0;
        ctx = self->ctx;
        var1 = (void **)ctx->var1;
      }
      if ( var1[1] )
      {
        free(var1[1]);
        *((_QWORD *)self->ctx->var1 + 1) = 0;
        ctx = self->ctx;
      }
    }
    var0 = (void **)ctx->var0;
    if ( ctx->var0 )
    {
      if ( *var0 )
      {
        free(*var0);
        *(_QWORD *)self->ctx->var0 = 0;
        ctx = self->ctx;
        var0 = (void **)ctx->var0;
      }
      if ( var0[1] )
      {
        free(var0[1]);
        *((_QWORD *)self->ctx->var0 + 1) = 0;
        ctx = self->ctx;
      }
    }
    sub_10017AB3C(ctx);
    self->ctx = 0;
  }
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWSSRBackend;
  -[DLWSSRBackend dealloc](&v8, "dealloc");
}