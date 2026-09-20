// -[DLWMkcpObfsDTLS init] @ 0x10044f54c
DLWMkcpObfsDTLS *__cdecl -[DLWMkcpObfsDTLS init](DLWMkcpObfsDTLS *self, SEL a2)
{
  DLWMkcpObfsDTLS *v2; // x0
  DLWMkcpObfsDTLS *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWMkcpObfsDTLS;
  v2 = -[DLWMkcpObfsDTLS init](&v5, "init");
  v3 = v2;
  if ( v2 )
  {
    -[DLWMkcpObfs setSize:](v2, "setSize:", 13);
    -[DLWMkcpObfsDTLS setEpoch:](v3, "setEpoch:", (unsigned __int16)arc4random_uniform(0xFFFFu));
    -[DLWMkcpObfsDTLS setLength:](v3, "setLength:", 17);
    -[DLWMkcpObfsDTLS setSequence:](v3, "setSequence:", 0);
  }
  return v3;
}
