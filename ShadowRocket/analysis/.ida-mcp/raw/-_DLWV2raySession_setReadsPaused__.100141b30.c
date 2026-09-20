// -[DLWV2raySession setReadsPaused:] @ 0x100141b30 size=0x50
void __cdecl -[DLWV2raySession setReadsPaused:](DLWV2raySession *self, SEL a2, bool a3)
{
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWV2raySession;
  -[DLWMuxSession setReadsPaused:](&v5, "setReadsPaused:");
  if ( !a3 )
    -[DLWV2raySession continueRead](self, "continueRead");
}