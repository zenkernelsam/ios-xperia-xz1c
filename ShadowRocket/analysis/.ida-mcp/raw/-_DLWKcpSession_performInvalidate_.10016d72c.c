// -[DLWKcpSession performInvalidate] @ 0x10016d72c size=0xe8
void __cdecl -[DLWKcpSession performInvalidate](DLWKcpSession *self, SEL a2)
{
  DLWKcpBlockCrypt *block; // x0
  DLWLogger *v4; // x20
  NSString *v5; // x19
  objc_super v6; // [xsp+10h] [xbp-30h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWKcpSession;
  -[DLWMuxSession performInvalidate](&v6, "performInvalidate");
  -[DLWKcpSession cleanup](self, "cleanup");
  if ( self->kcp )
  {
    ikcp_release();
    self->kcp = 0;
  }
  block = self->block;
  if ( block )
  {
    self->block = 0;
    objc_release(block);
  }
  if ( byte_100804E10 == 1 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v4, "log:format:", 3, CFSTR("kcp session <%@> release"), v5);
    objc_release(v5);
    objc_release(v4);
  }
}