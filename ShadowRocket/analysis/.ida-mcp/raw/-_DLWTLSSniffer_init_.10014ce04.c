// -[DLWTLSSniffer init] @ 0x10014ce04
DLWTLSSniffer *__cdecl -[DLWTLSSniffer init](DLWTLSSniffer *self, SEL a2)
{
  DLWTLSSniffer *v2; // x19
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWTLSSniffer;
  v2 = -[DLWTLSSniffer init](&v4, "init");
  if ( v2 )
    v2->record = (tls_record_s *)calloc(1u, 0x20u);
  return v2;
}
