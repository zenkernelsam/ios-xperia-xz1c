// -[DLWServerObfsParameters init] @ 0x1000287e8
DLWServerObfsParameters *__cdecl -[DLWServerObfsParameters init](DLWServerObfsParameters *self, SEL a2)
{
  DLWServerObfsParameters *v2; // x0
  DLWServerObfsParameters *v3; // x19
  NSString *host; // x0
  void *v5; // x20
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWServerObfsParameters;
  v2 = -[DLWServerObfsParameters init](&v7, "init");
  v3 = v2;
  if ( v2 )
  {
    host = v2->_host;
    v3->_host = (NSString *)&stru_100735290;
    objc_release(host);
    v5 = (void *)__NSDictionary0__;
    objc_storeStrong((id *)&v3->_headers, __NSDictionary0__);
    objc_storeStrong((id *)&v3->_options, v5);
  }
  return v3;
}
