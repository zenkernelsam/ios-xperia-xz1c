// -[DLWMkcpObfsDNS init] @ 0x10044f918
DLWMkcpObfsDNS *__cdecl -[DLWMkcpObfsDNS init](DLWMkcpObfsDNS *self, SEL a2)
{
  DLWMkcpObfsDNS *v2; // x19
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWMkcpObfsDNS;
  v2 = -[DLWMkcpObfsDNS init](&v4, "init");
  if ( v2 )
    -[DLWMkcpObfsDNS setNumber:](v2, "setNumber:", (unsigned __int16)arc4random_uniform(0xFFFFu));
  return v2;
}
