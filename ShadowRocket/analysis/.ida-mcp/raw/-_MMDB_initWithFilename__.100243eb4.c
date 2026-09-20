// -[MMDB initWithFilename:] @ 0x100243eb4
MMDB *__cdecl -[MMDB initWithFilename:](MMDB *self, SEL a2, id a3)
{
  id v4; // x19
  MMDB *v5; // x0
  MMDB *v6; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___MMDB;
  v5 = -[MMDB init](&v8, "init");
  v6 = v5;
  if ( v5 )
    -[MMDB loadAtPath:](v5, "loadAtPath:", v4);
  objc_release(v4);
  return v6;
}
