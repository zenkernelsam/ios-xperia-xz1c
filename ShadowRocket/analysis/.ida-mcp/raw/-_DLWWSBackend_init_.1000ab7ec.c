// -[DLWWSBackend init] @ 0x1000ab7ec size=0x50
DLWWSBackend *__cdecl -[DLWWSBackend init](DLWWSBackend *self, SEL a2)
{
  DLWWSBackend *v2; // x0
  DLWWSBackend *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWWSBackend;
  v2 = -[DLWBackend init](&v5, "init");
  v3 = v2;
  if ( v2 )
    -[DLWWSBackend commonInit](v2, "commonInit");
  return v3;
}