// -[DLWHTTP2Session setReadsPaused:] @ 0x1000fe660 size=0x50
void __cdecl -[DLWHTTP2Session setReadsPaused:](DLWHTTP2Session *self, SEL a2, bool a3)
{
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWHTTP2Session;
  -[DLWMuxSession setReadsPaused:](&v5, "setReadsPaused:");
  if ( !a3 )
    -[DLWHTTP2Session continueRead](self, "continueRead");
}