// -[DLWCloakTLS initWithObfs:] @ 0x10013f780
DLWCloakTLS *__cdecl -[DLWCloakTLS initWithObfs:](DLWCloakTLS *self, SEL a2, id a3)
{
  id v4; // x19
  DLWCloakTLS *v5; // x0
  DLWCloakTLS *v6; // x20
  NSMutableData *v7; // x21
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWCloakTLS;
  v5 = -[DLWCloakTLS init](&v9, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWCloakTLS setObfs:](v5, "setObfs:", v4);
    v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 4096));
    -[DLWCloakTLS setData:](v6, "setData:", v7);
    objc_release(v7);
  }
  objc_release(v4);
  return v6;
}
