// -[DLWServerManager _serverWithChain:] @ 0x10006f384
id __cdecl -[DLWServerManager _serverWithChain:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x21
  NSMutableDictionary *v5; // x22
  void *v6; // x19
  __int64 v7; // x0
  id v8; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
  objc_release(v4);
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_opt_class(&OBJC_CLASS___DLWGroup);
    if ( (objc_opt_isKindOfClass(v6, v7) & 1) != 0 )
    {
      v8 = objc_retainAutoreleasedReturnValue(
             -[DLWServerManager _proxyServerWithGroup:speedTest:depth:](
               self,
               "_proxyServerWithGroup:speedTest:depth:",
               v6,
               0,
               5));
      objc_release(v6);
      v6 = v8;
    }
  }
  return objc_autoreleaseReturnValue(v6);
}
