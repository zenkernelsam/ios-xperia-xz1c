// -[DLWTUICSession setReadsPaused:] @ 0x100096ce0 size=0xa4
void __cdecl -[DLWTUICSession setReadsPaused:](DLWTUICSession *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w20
  unsigned int flags; // w9
  DLWDispatchUDPSocket *v6; // x19
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v3 = a3;
  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWTUICSession;
  -[DLWMuxSession setReadsPaused:](&v7, "setReadsPaused:");
  flags = self->flags;
  if ( v3 )
  {
    if ( (flags & 0x400) != 0 )
      return;
    self->flags = flags | 0x400;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession socket](self, "socket"));
    -[DLWDispatchUDPSocket suspendReadSource](v6, "suspendReadSource");
  }
  else
  {
    self->flags = flags & 0xFFFFFBFF;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession socket](self, "socket"));
    -[DLWDispatchUDPSocket resumeReadSource](v6, "resumeReadSource");
  }
  objc_release(v6);
}