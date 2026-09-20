// -[DLWIcmpPing initWithDelegate:dispatchQueue:] @ 0x100161c90
DLWIcmpPing *__cdecl -[DLWIcmpPing initWithDelegate:dispatchQueue:](DLWIcmpPing *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWIcmpPing *v8; // x0
  DLWIcmpPing *v9; // x21
  objc_super v11; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWIcmpPing;
  v8 = -[DLWIcmpPing init](&v11, "init");
  v9 = v8;
  if ( v8 )
  {
    -[DLWIcmpPing setDelegate:](v8, "setDelegate:", v6);
    -[DLWIcmpPing setQueue:](v9, "setQueue:", v7);
    -[DLWIcmpPing setSequenceNumber:](v9, "setSequenceNumber:", 1);
    -[DLWIcmpPing setIdentifier:](v9, "setIdentifier:", (unsigned __int16)arc4random());
  }
  objc_release(v7);
  objc_release(v6);
  return v9;
}
