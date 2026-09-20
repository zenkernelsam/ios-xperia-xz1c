// -[DLWMkcpObfsWireguard init] @ 0x10044f37c
DLWMkcpObfsWireguard *__cdecl -[DLWMkcpObfsWireguard init](DLWMkcpObfsWireguard *self, SEL a2)
{
  DLWMkcpObfsWireguard *v2; // x0
  DLWMkcpObfsWireguard *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWMkcpObfsWireguard;
  v2 = -[DLWMkcpObfsWireguard init](&v5, "init");
  v3 = v2;
  if ( v2 )
    -[DLWMkcpObfs setSize:](v2, "setSize:", 4);
  return v3;
}
