// -[DLWIcmpHeader initWithData:] @ 0x100046298
DLWIcmpHeader *__cdecl -[DLWIcmpHeader initWithData:](DLWIcmpHeader *self, SEL a2, id a3)
{
  id v4; // x19
  DLWIcmpHeader *v5; // x0
  DLWIcmpHeader *v6; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWIcmpHeader;
  v5 = -[DLWIcmpHeader init](&v8, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWIcmpHeader setCount:](v5, "setCount:", 1);
    -[DLWIcmpHeader setData:](v6, "setData:", v4);
  }
  objc_release(v4);
  return v6;
}
