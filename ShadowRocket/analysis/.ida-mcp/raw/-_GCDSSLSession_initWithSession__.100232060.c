// -[GCDSSLSession initWithSession:] @ 0x100232060 size=0x58
GCDSSLSession *__cdecl -[GCDSSLSession initWithSession:](GCDSSLSession *self, SEL a2, ssl_session_st *a3)
{
  GCDSSLSession *v4; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___GCDSSLSession;
  v4 = -[GCDSSLSession init](&v6, "init");
  if ( v4 )
  {
    sub_10035A478(a3);
    v4->_session = a3;
  }
  return v4;
}