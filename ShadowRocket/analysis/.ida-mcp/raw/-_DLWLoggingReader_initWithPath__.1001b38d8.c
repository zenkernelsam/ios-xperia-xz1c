// -[DLWLoggingReader initWithPath:] @ 0x1001b38d8
DLWLoggingReader *__cdecl -[DLWLoggingReader initWithPath:](DLWLoggingReader *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLoggingReader *v5; // x0
  DLWLoggingReader *v6; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWLoggingReader;
  v5 = -[DLWLoggingReader init](&v8, "init");
  v6 = v5;
  if ( v5 )
    -[DLWLoggingReader setPath:](v5, "setPath:", v4);
  objc_release(v4);
  return v6;
}
