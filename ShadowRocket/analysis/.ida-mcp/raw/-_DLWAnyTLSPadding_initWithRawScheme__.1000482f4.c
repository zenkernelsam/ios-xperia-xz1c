// -[DLWAnyTLSPadding initWithRawScheme:] @ 0x1000482f4
DLWAnyTLSPadding *__cdecl -[DLWAnyTLSPadding initWithRawScheme:](DLWAnyTLSPadding *self, SEL a2, id a3)
{
  id v4; // x19
  DLWAnyTLSPadding *v5; // x0
  DLWAnyTLSPadding *v6; // x20
  DLWAnyTLSPadding *v7; // x21
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWAnyTLSPadding;
  v5 = -[DLWAnyTLSPadding init](&v9, "init");
  v6 = v5;
  if ( v5 && !-[DLWAnyTLSPadding updateSchemeWithString:](v5, "updateSchemeWithString:", v4) )
    v7 = 0;
  else
    v7 = objc_retain(v6);
  objc_release(v4);
  objc_release(v6);
  return v7;
}
