// -[DLWServerManager _proxyServerWithGroup:speedTest:depth:] @ 0x10006e9b4
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWServerManager _proxyServerWithGroup:speedTest:depth:](
        DLWServerManager *self,
        SEL a2,
        id a3,
        bool a4,
        signed __int64 a5)
{
  _BOOL8 v6; // x21
  id v8; // x0
  void *v9; // x19
  void *v10; // x0
  void *v11; // x20
  NSMutableDictionary *v12; // x25
  void *v13; // x24
  __int64 v14; // x0
  id v15; // x0
  void *v16; // x21

  v6 = a4;
  v8 = objc_retain(a3);
  v9 = v8;
  if ( v6 )
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "serverId"));
  else
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "selectedServerId"));
  v11 = v10;
  if ( v10 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
    v13 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v12, "objectForKeyedSubscript:", v11));
    objc_release(v12);
    if ( v13 )
    {
      v14 = objc_opt_class(&OBJC_CLASS___DLWGroup);
      if ( (objc_opt_isKindOfClass(v13, v14) & 1) == 0 )
      {
        v15 = objc_retain(v13);
        goto LABEL_12;
      }
      if ( a5 >= 1 )
      {
        v15 = objc_retainAutoreleasedReturnValue(
                -[DLWServerManager _proxyServerWithGroup:speedTest:depth:](
                  self,
                  "_proxyServerWithGroup:speedTest:depth:",
                  v13,
                  v6,
                  a5 - 1));
LABEL_12:
        v16 = v15;
        goto LABEL_13;
      }
    }
    v16 = 0;
LABEL_13:
    objc_release(v13);
    goto LABEL_14;
  }
  v16 = 0;
LABEL_14:
  objc_release(v11);
  objc_release(v9);
  return objc_autoreleaseReturnValue(v16);
}
