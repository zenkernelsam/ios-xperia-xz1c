// -[DLWServerManager serverWithName:] @ 0x10006ec74
id __cdecl -[DLWServerManager serverWithName:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x22
  NSMutableArray *v5; // x19
  id v6; // x21
  void *v7; // x19
  id v8; // x0
  void *v9; // x21
  unsigned int v10; // w22
  id v11; // x20
  NSMutableDictionary *v12; // x22
  __int64 v13; // x0
  id v14; // x22
  id v15; // x0
  void *v16; // x22
  NSMutableDictionary *v17; // x23
  __int64 v18; // x0
  id v19; // x22
  NSMutableDictionary *v20; // x21
  void *v21; // x22
  NSMutableDictionary *v22; // x22

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    os_unfair_lock_lock(&self->_lock);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
    v6 = -[NSMutableArray count](v5, "count");
    objc_release(v5);
    if ( !v6 )
    {
      os_unfair_lock_unlock(&self->_lock);
      v11 = 0;
LABEL_27:
      objc_release(v6);
      goto LABEL_28;
    }
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uppercaseString"));
    objc_release(v4);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serverOrGroup](self, "serverOrGroup"));
    if ( v8
      && (v9 = v8, v10 = (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("PROXY")), objc_release(v9), v10) )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serverOrGroup](self, "serverOrGroup"));
      if ( !v6 )
      {
LABEL_18:
        v20 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
        v21 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v20, "objectForKeyedSubscript:", CFSTR("current")));
        objc_release(v21);
        objc_release(v20);
        if ( v21 )
        {
          v22 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
          v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v22, "objectForKeyedSubscript:", CFSTR("current")));
LABEL_22:
          objc_release(v22);
          goto LABEL_23;
        }
        v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager _currentServer](self, "_currentServer"));
        if ( v6 )
        {
          v22 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v22, "setObject:forKeyedSubscript:", v6, CFSTR("current"));
          goto LABEL_22;
        }
LABEL_23:
        os_unfair_lock_unlock(&self->_lock);
        if ( ((unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DIRECT")) & 1) != 0
          || ((unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("REJECT")) & 1) != 0
          || ((unsigned int)objc_msgSend(v7, "hasPrefix:", CFSTR("REJECT-")) & 1) != 0 )
        {
          v11 = 0;
          v4 = v7;
        }
        else
        {
          v11 = objc_retain(v6);
          v4 = v7;
          v6 = v11;
        }
        goto LABEL_27;
      }
    }
    else
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
      v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v12, "objectForKeyedSubscript:", v7));
      objc_release(v12);
      if ( !v6
        || (v13 = objc_opt_class(&OBJC_CLASS___DLWGroup), (objc_opt_isKindOfClass(v6, v13) & 1) != 0)
        && (v14 = objc_retainAutoreleasedReturnValue(
                    -[DLWServerManager _proxyServerWithGroup:speedTest:depth:](
                      self,
                      "_proxyServerWithGroup:speedTest:depth:",
                      v6,
                      1,
                      5)),
            objc_release(v6),
            (v6 = v14) == 0) )
      {
        v15 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serverOrGroup](self, "serverOrGroup"));
        v16 = v15;
        if ( v15 )
        {
          v6 = objc_retain(v15);
        }
        else
        {
          v17 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
          v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v17, "objectForKeyedSubscript:", CFSTR("PROXY")));
          objc_release(v17);
        }
        objc_release(v16);
        if ( !v6 )
          goto LABEL_18;
      }
    }
    v18 = objc_opt_class(&OBJC_CLASS___DLWGroup);
    if ( (objc_opt_isKindOfClass(v6, v18) & 1) == 0 )
      goto LABEL_23;
    v19 = objc_retainAutoreleasedReturnValue(
            -[DLWServerManager _proxyServerWithGroup:speedTest:depth:](
              self,
              "_proxyServerWithGroup:speedTest:depth:",
              v6,
              1,
              5));
    objc_release(v6);
    v6 = v19;
    if ( v19 )
      goto LABEL_23;
    goto LABEL_18;
  }
  v11 = 0;
LABEL_28:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v11);
}
