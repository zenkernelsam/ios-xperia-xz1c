// -[DLWServerFragment initWithString:] @ 0x10005e2b4
DLWServerFragment *__cdecl -[DLWServerFragment initWithString:](DLWServerFragment *self, SEL a2, id a3)
{
  id v4; // x19
  DLWServerFragment *v5; // x0
  DLWServerFragment *v6; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWServerFragment;
  v5 = -[DLWServerFragment init](&v8, "init");
  v6 = v5;
  if ( v5 )
    -[DLWServerFragment parseFragment:](v5, "parseFragment:", v4);
  objc_release(v4);
  return v6;
}
