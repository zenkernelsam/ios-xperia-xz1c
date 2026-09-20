// -[DLWTcpPing initWithDelegate:dispatchQueue:] @ 0x1001bd590
DLWTcpPing *__cdecl -[DLWTcpPing initWithDelegate:dispatchQueue:](DLWTcpPing *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWTcpPing *v8; // x0
  DLWTcpPing *v9; // x21
  objc_super v11; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWTcpPing;
  v8 = -[DLWTcpPing init](&v11, "init");
  v9 = v8;
  if ( v8 )
  {
    -[DLWTcpPing setDelegate:](v8, "setDelegate:", v6);
    -[DLWTcpPing setQueue:](v9, "setQueue:", v7);
    -[DLWTcpPing setSequenceNumber:](v9, "setSequenceNumber:", -1);
  }
  objc_release(v7);
  objc_release(v6);
  return v9;
}
