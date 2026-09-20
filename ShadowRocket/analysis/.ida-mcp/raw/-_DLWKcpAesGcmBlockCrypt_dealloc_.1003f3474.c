// -[DLWKcpAesGcmBlockCrypt dealloc] @ 0x1003f3474
void __cdecl -[DLWKcpAesGcmBlockCrypt dealloc](DLWKcpAesGcmBlockCrypt *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  if ( self->_ctxInitialized )
    sub_100265520(&self->_ctx, a2);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWKcpAesGcmBlockCrypt;
  -[DLWKcpAesGcmBlockCrypt dealloc](&v3, "dealloc");
}
