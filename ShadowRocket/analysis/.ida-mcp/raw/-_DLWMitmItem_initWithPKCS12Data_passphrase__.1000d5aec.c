// -[DLWMitmItem initWithPKCS12Data:passphrase:] @ 0x1000d5aec
DLWMitmItem *__cdecl -[DLWMitmItem initWithPKCS12Data:passphrase:](DLWMitmItem *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWMitmItem *v8; // x0
  DLWMitmItem *v9; // x21
  DLWMitmItem *v10; // x22
  objc_super v12; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWMitmItem;
  v8 = -[DLWMitmItem init](&v12, "init");
  v9 = v8;
  if ( v8 && !-[DLWMitmItem parseWithPKCS12Data:passphrase:](v8, "parseWithPKCS12Data:passphrase:", v6, v7) )
    v10 = 0;
  else
    v10 = objc_retain(v9);
  objc_release(v7);
  objc_release(v6);
  objc_release(v9);
  return v10;
}
