// -[DLWMkcpObfsUTP init] @ 0x10044f438
DLWMkcpObfsUTP *__cdecl -[DLWMkcpObfsUTP init](DLWMkcpObfsUTP *self, SEL a2)
{
  DLWMkcpObfsUTP *v2; // x0
  DLWMkcpObfsUTP *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWMkcpObfsUTP;
  v2 = -[DLWMkcpObfsUTP init](&v5, "init");
  v3 = v2;
  if ( v2 )
  {
    -[DLWMkcpObfs setSize:](v2, "setSize:", 4);
    -[DLWMkcpObfsUTP setConnectionId:](v3, "setConnectionId:", (unsigned __int16)arc4random_uniform(0xFFFFu));
  }
  return v3;
}
