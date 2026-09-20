// -[DLWMkcpObfsSRTP init] @ 0x10044f7b4
DLWMkcpObfsSRTP *__cdecl -[DLWMkcpObfsSRTP init](DLWMkcpObfsSRTP *self, SEL a2)
{
  DLWMkcpObfsSRTP *v2; // x0
  DLWMkcpObfsSRTP *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWMkcpObfsSRTP;
  v2 = -[DLWMkcpObfsSRTP init](&v5, "init");
  v3 = v2;
  if ( v2 )
  {
    -[DLWMkcpObfs setSize:](v2, "setSize:", 4);
    -[DLWMkcpObfsSRTP setNumber:](v3, "setNumber:", (unsigned __int16)arc4random_uniform(0xFFFFu));
    -[DLWMkcpObfsSRTP setHeader:](v3, "setHeader:", 46568);
  }
  return v3;
}
