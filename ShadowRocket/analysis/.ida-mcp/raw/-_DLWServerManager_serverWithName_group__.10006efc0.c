// -[DLWServerManager serverWithName:group:] @ 0x10006efc0
id __cdecl -[DLWServerManager serverWithName:group:](DLWServerManager *self, SEL a2, id a3, id *a4)
{
  id v6; // x23
  void *v7; // x19
  NSMutableArray *v8; // x22
  void *v9; // x23
  id v10; // x0
  void *v11; // x22
  unsigned int v12; // w23
  id v13; // x22
  NSMutableDictionary *v14; // x23
  __int64 v15; // x0
  id v16; // x23
  id v17; // x0
  void *v18; // x23
  NSMutableDictionary *v20; // x24
  __int64 v21; // x0
  id v22; // x23
  NSMutableDictionary *v23; // x22
  void *v24; // x23
  NSMutableDictionary *v25; // x23
  NSMutableDictionary *v26; // x23
  __int64 v27; // x0
  id v28; // x21
  id v29; // x0
  void *v30; // x22

  v6 = objc_retain(a3);
  if ( !objc_msgSend(v6, "length") )
  {
    v13 = 0;
    v7 = v6;
    goto LABEL_17;
  }
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uppercaseString"));
  objc_release(v6);
  if ( ((unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DIRECT")) & 1) != 0
    || ((unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("REJECT")) & 1) != 0
    || ((unsigned int)objc_msgSend(v7, "hasPrefix:", CFSTR("REJECT-")) & 1) != 0 )
  {
LABEL_16:
    v13 = 0;
    goto LABEL_17;
  }
  os_unfair_lock_lock(&self->_lock);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  v9 = -[NSMutableArray count](v8, "count");
  objc_release(v8);
  if ( !v9 )
  {
    os_unfair_lock_unlock(&self->_lock);
    goto LABEL_16;
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serverOrGroup](self, "serverOrGroup"));
  if ( v10
    && (v11 = v10, v12 = (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("PROXY")), objc_release(v11), v12) )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serverOrGroup](self, "serverOrGroup"));
  }
  else
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
    v13 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v14, "objectForKeyedSubscript:", v7));
    objc_release(v14);
    if ( v13 )
    {
      v15 = objc_opt_class(&OBJC_CLASS___DLWGroup);
      if ( (objc_opt_isKindOfClass(v13, v15) & 1) == 0
        || (v16 = objc_retainAutoreleasedReturnValue(
                    -[DLWServerManager _proxyServerResultWithGroup:speedTest:depth:](
                      self,
                      "_proxyServerResultWithGroup:speedTest:depth:",
                      v13,
                      1,
                      5)),
            objc_release(v13),
            (v13 = v16) != 0) )
      {
LABEL_21:
        v21 = objc_opt_class(&OBJC_CLASS___DLWGroup);
        if ( (objc_opt_isKindOfClass(v13, v21) & 1) == 0 )
          goto LABEL_28;
        v22 = objc_retainAutoreleasedReturnValue(
                -[DLWServerManager _proxyServerResultWithGroup:speedTest:depth:](
                  self,
                  "_proxyServerResultWithGroup:speedTest:depth:",
                  v13,
                  1,
                  5));
        objc_release(v13);
        v13 = v22;
        if ( v22 )
          goto LABEL_28;
        goto LABEL_23;
      }
    }
    v17 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serverOrGroup](self, "serverOrGroup"));
    v18 = v17;
    if ( v17 )
    {
      v13 = objc_retain(v17);
    }
    else
    {
      v20 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
      v13 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v20, "objectForKeyedSubscript:", CFSTR("PROXY")));
      objc_release(v20);
    }
    objc_release(v18);
  }
  if ( v13 )
    goto LABEL_21;
LABEL_23:
  v23 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
  v24 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v23, "objectForKeyedSubscript:", CFSTR("current")));
  objc_release(v24);
  objc_release(v23);
  if ( v24 )
  {
    v25 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
    v13 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v25, "objectForKeyedSubscript:", CFSTR("current")));
    objc_release(v25);
    os_unfair_lock_unlock(&self->_lock);
    if ( !v13 )
      goto LABEL_17;
    goto LABEL_29;
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServerManager _currentServer](self, "_currentServer"));
  if ( !v13 )
  {
    os_unfair_lock_unlock(&self->_lock);
    goto LABEL_17;
  }
  v26 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v26, "setObject:forKeyedSubscript:", v13, CFSTR("current"));
  objc_release(v26);
LABEL_28:
  os_unfair_lock_unlock(&self->_lock);
LABEL_29:
  v27 = objc_opt_class(&OBJC_CLASS___DLWServerResult);
  if ( (objc_opt_isKindOfClass(v13, v27) & 1) != 0 )
  {
    v28 = objc_retain(v13);
    v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "group"));
    v30 = v29;
    if ( !v29 )
      v29 = *a4;
    *a4 = objc_retainAutorelease(v29);
    objc_release(v30);
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "server"));
    objc_release(v28);
    objc_release(v28);
  }
LABEL_17:
  objc_release(v7);
  return objc_autoreleaseReturnValue(v13);
}
