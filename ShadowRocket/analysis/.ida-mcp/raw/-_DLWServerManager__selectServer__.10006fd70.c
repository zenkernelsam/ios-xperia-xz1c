// -[DLWServerManager _selectServer:] @ 0x10006fd70
void __cdecl -[DLWServerManager _selectServer:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x21
  void *v6; // x22
  void *v7; // x23
  void *v8; // x21
  unsigned __int8 v9; // w22
  id v10; // x0
  void *v11; // x8
  id v12; // x20
  void *v13; // x21
  id v14; // x20
  void *v15; // x21
  id v16; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v6));
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  if ( !v7 )
    -[DLWServerManager _addServerObject:](self, "_addServerObject:", v4);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
  v9 = (unsigned __int8)objc_msgSend(v8, "isEqualToString:", qword_100801478);
  objc_release(v8);
  if ( (v9 & 1) == 0 )
  {
    -[DLWServerManager setServerIdChanged:](self, "setServerIdChanged:", 1);
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
    v11 = (void *)qword_100801478;
    qword_100801478 = (__int64)v10;
    objc_release(v11);
  }
  if ( -[DLWServerManager serverIdChanged](self, "serverIdChanged") )
  {
    -[DLWServerManager setWidgetServersChanged:](self, "setWidgetServersChanged:", 1);
    v12 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
    objc_msgSend(v12, "setProxyServerId:", v13);
    objc_release(v13);
    objc_release(v12);
    v14 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "localizedDescription"));
    objc_msgSend(v14, "setProxyServerName:", v15);
    objc_release(v15);
    objc_release(v14);
    v16 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    objc_msgSend(v16, "synchronize");
    objc_release(v16);
  }
  objc_release(v4);
}
