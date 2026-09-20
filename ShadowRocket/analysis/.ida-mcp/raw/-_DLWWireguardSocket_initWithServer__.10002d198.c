// -[DLWWireguardSocket initWithServer:] @ 0x10002d198
DLWWireguardSocket *__cdecl -[DLWWireguardSocket initWithServer:](DLWWireguardSocket *self, SEL a2, id a3)
{
  DLWWireguardSocket *v3; // x0
  DLWWireguardSocket *v4; // x19
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWWireguardSocket;
  v3 = -[DLWLowSocket initWithServer:](&v6, "initWithServer:", a3);
  v4 = v3;
  if ( v3 )
  {
    -[DLWLowSocket setupNetwork](v3, "setupNetwork");
    -[DLWWireguardSocket parseObfsParam](v4, "parseObfsParam");
    -[DLWWireguardSocket parseReserved](v4, "parseReserved");
  }
  return v4;
}
