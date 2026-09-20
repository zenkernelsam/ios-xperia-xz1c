// -[DLWMitmItem initWithConfig:] @ 0x1000d5a58
DLWMitmItem *__cdecl -[DLWMitmItem initWithConfig:](DLWMitmItem *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMitmItem *v5; // x0
  DLWMitmItem *v6; // x20
  DLWMitmItem *v7; // x21
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWMitmItem;
  v5 = -[DLWMitmItem init](&v9, "init");
  v6 = v5;
  if ( v5 && !-[DLWMitmItem parseWithConfig:](v5, "parseWithConfig:", v4) )
    v7 = 0;
  else
    v7 = objc_retain(v6);
  objc_release(v4);
  objc_release(v6);
  return v7;
}
