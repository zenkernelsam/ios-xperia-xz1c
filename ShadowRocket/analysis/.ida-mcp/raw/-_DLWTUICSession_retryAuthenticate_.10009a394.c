// -[DLWTUICSession retryAuthenticate] @ 0x10009a394 size=0x29c
void __cdecl -[DLWTUICSession retryAuthenticate](DLWTUICSession *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21
  DLWServer *v5; // x20
  NSString *v6; // x21
  unsigned int v7; // w22
  int lastError; // w8
  bool v9; // zf
  DLWLogger *v10; // x20
  NSString *v11; // x21
  DLWLogger *v12; // x20
  NSString *v13; // x19
  objc_super v14; // [xsp+10h] [xbp-40h] BYREF

  if ( self->conn && (self->flags & 1) == 0 )
  {
    self->lastError = 0;
    if ( -[DLWTUICSession sendAuthenticate](self, "sendAuthenticate") )
    {
      if ( byte_100804E10 == 1 )
      {
        v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("tuic session <%@> auth ok"), v4);
        objc_release(v4);
        objc_release(v3);
      }
      self->flags &= 0xFFFFBDFF;
      -[DLWTUICSession updateAdjustTimer](self, "updateAdjustTimer");
      v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWServer type](v5, "type"));
      v7 = -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("TUIC"));
      objc_release(v6);
      objc_release(v5);
      if ( v7 )
        -[DLWTUICSession startHeartbeat](self, "startHeartbeat");
      self->flags |= 1u;
      v14.receiver = self;
      v14.super_class = (Class)&OBJC_CLASS___DLWTUICSession;
      -[DLWMuxWindowSession notifyDidHandshake](&v14, "notifyDidHandshake");
    }
    else
    {
      lastError = self->lastError;
      v9 = lastError == -208 || lastError == 0;
      if ( v9 || lastError == -206 )
      {
        self->lastError = 0;
        if ( byte_100804E10 == 1 )
        {
          v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("tuic session <%@> auth pending"), v11);
          objc_release(v11);
          objc_release(v10);
        }
        self->flags |= 0x4200u;
        -[DLWTUICSession updateFlushTimer](self, "updateFlushTimer");
        -[DLWTUICSession updateAdjustTimer](self, "updateAdjustTimer");
      }
      else if ( byte_100804E10 == 1 )
      {
        v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v12, "log:format:", 3, CFSTR("tuic session <%@> auth fail"), v13);
        objc_release(v13);
        objc_release(v12);
      }
    }
  }
}