// -[DLWHysteriaSession setReadsPaused:] @ 0x10019d860 size=0x18c
void __cdecl -[DLWHysteriaSession setReadsPaused:](DLWHysteriaSession *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w20
  unsigned int flags; // w8
  DLWLogger *v6; // x20
  NSString *v7; // x21
  DLWDispatchUDPSocket *v8; // x19
  DLWLogger *v9; // x20
  NSString *v10; // x21
  objc_super v11; // [xsp+10h] [xbp-30h] BYREF

  v3 = a3;
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWHysteriaSession;
  -[DLWMuxSession setReadsPaused:](&v11, "setReadsPaused:");
  if ( v3 )
  {
    flags = self->flags;
    if ( (flags & 0x40000) != 0 )
      return;
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v6, "log:format:", 3, CFSTR("hysteria session <%@> suspend read from server"), v7);
      objc_release(v7);
      objc_release(v6);
      flags = self->flags;
    }
    self->flags = flags | 0x40000;
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession socket](self, "socket"));
    -[DLWDispatchUDPSocket suspendReadSource](v8, "suspendReadSource");
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v9, "log:format:", 3, CFSTR("hysteria session <%@> resume read from server"), v10);
      objc_release(v10);
      objc_release(v9);
    }
    self->flags &= ~0x40000u;
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession socket](self, "socket"));
    -[DLWDispatchUDPSocket resumeReadSource](v8, "resumeReadSource");
  }
  objc_release(v8);
}