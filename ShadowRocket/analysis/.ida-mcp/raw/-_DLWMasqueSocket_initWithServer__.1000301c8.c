// -[DLWMasqueSocket initWithServer:] @ 0x1000301c8
DLWMasqueSocket *__cdecl -[DLWMasqueSocket initWithServer:](DLWMasqueSocket *self, SEL a2, id a3)
{
  DLWMasqueSocket *v3; // x0
  DLWMasqueSocket *v4; // x19
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWMasqueSocket;
  v3 = -[DLWLowSocket initWithServer:](&v6, "initWithServer:", a3);
  v4 = v3;
  if ( v3 )
  {
    -[DLWMasqueSocket setSessionState:](v3, "setSessionState:", 0);
    -[DLWLowSocket setupNetwork](v4, "setupNetwork");
    -[DLWMasqueSocket clampMasqueMTU](v4, "clampMasqueMTU");
  }
  return v4;
}
