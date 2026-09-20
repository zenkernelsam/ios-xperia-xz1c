// -[DLWSSHSession setReadsPaused:] @ 0x1000e8b14 size=0xa0
void __cdecl -[DLWSSHSession setReadsPaused:](DLWSSHSession *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w20
  unsigned int flags; // w8
  int v6; // w8
  bool v7; // zf
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v3 = a3;
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWSSHSession;
  -[DLWMuxSession setReadsPaused:](&v8, "setReadsPaused:");
  flags = self->flags;
  if ( v3 )
  {
    if ( (flags & 0x800) == 0 )
    {
      self->flags = flags | 0x800;
      -[DLWSSHSession suspendReadSource](self, "suspendReadSource");
    }
  }
  else
  {
    self->flags = flags & 0xFFFFF7FF;
    v6 = flags & 0x100;
    if ( self->session )
      v7 = v6 == 0;
    else
      v7 = 1;
    if ( v7 )
      -[DLWSSHSession resumeReadSource](self, "resumeReadSource");
    else
      -[DLWSSHSession libssh_do_read](self, "libssh_do_read");
  }
}