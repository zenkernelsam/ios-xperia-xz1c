// -[DLWMDNSSocket initWithDelegate:queue:] @ 0x1001c0230
DLWMDNSSocket *__cdecl -[DLWMDNSSocket initWithDelegate:queue:](DLWMDNSSocket *self, SEL a2, id a3, id a4)
{
  __int64 v4; // x1
  DLWMDNSSocket *v5; // x19
  __int64 v6; // x0
  NSMutableDictionary *queryInfos; // x8
  objc_super v9; // [xsp+0h] [xbp-20h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWMDNSSocket;
  v5 = -[DLWDNSBaseSocket initWithDelegate:queue:](&v9, "initWithDelegate:queue:", a3, a4);
  if ( v5 )
  {
    v6 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v4);
    queryInfos = v5->_queryInfos;
    v5->_queryInfos = (NSMutableDictionary *)v6;
    objc_release(queryInfos);
  }
  return v5;
}
