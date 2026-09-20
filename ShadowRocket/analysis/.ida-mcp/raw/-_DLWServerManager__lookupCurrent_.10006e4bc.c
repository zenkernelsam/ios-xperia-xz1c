// -[DLWServerManager _lookupCurrent] @ 0x10006e4bc
id __cdecl -[DLWServerManager _lookupCurrent](DLWServerManager *self, SEL a2)
{
  NSMutableDictionary *v3; // x21
  void *v4; // x19
  __int64 v5; // x0
  id v6; // x21
  id v7; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("PROXY")));
  objc_release(v3);
  if ( !v4 )
    goto LABEL_4;
  v5 = objc_opt_class(&OBJC_CLASS___DLWGroup);
  if ( (objc_opt_isKindOfClass(v4, v5) & 1) == 0 )
  {
    v7 = objc_retain(v4);
    goto LABEL_6;
  }
  v6 = objc_retainAutoreleasedReturnValue(
         -[DLWServerManager _proxyServerWithGroup:speedTest:depth:](
           self,
           "_proxyServerWithGroup:speedTest:depth:",
           v4,
           0,
           5));
  if ( !v6 )
  {
LABEL_4:
    v7 = objc_retainAutoreleasedReturnValue(-[DLWServerManager _currentServer](self, "_currentServer"));
LABEL_6:
    v6 = v7;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
