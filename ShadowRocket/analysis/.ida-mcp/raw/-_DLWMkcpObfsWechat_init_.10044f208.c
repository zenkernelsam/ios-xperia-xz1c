// -[DLWMkcpObfsWechat init] @ 0x10044f208
DLWMkcpObfsWechat *__cdecl -[DLWMkcpObfsWechat init](DLWMkcpObfsWechat *self, SEL a2)
{
  DLWMkcpObfsWechat *v2; // x0
  DLWMkcpObfsWechat *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWMkcpObfsWechat;
  v2 = -[DLWMkcpObfsWechat init](&v5, "init");
  v3 = v2;
  if ( v2 )
  {
    -[DLWMkcpObfs setSize:](v2, "setSize:", 13);
    -[DLWMkcpObfsWechat setSn:](v3, "setSn:", arc4random());
  }
  return v3;
}
