// -[DLWServerManager serverForDictionary:] @ 0x10006de88
id __cdecl -[DLWServerManager serverForDictionary:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x21
  NSMutableDictionary *v6; // x21
  void *v7; // x23
  void *v8; // x22
  void *v9; // x0
  void *v10; // x21
  void *v11; // x23
  unsigned int v12; // w22
  DLWServerIndexManager *v13; // x22
  void *v14; // x23
  id v15; // x21
  NSMutableDictionary *v16; // x23
  void *v17; // x21
  DLWServerIndexManager *v18; // x22
  void *v19; // x23
  id v20; // x21
  id v21; // x22
  unsigned int v22; // w23
  NSMutableDictionary *v23; // x23

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("uuid")));
  objc_release(v5);
  if ( !v5
    || (v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable")),
        v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("uuid"))),
        v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", v7)),
        objc_release(v7),
        objc_release(v6),
        !v8) )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("host")));
    if ( !v9 )
      goto LABEL_7;
    v10 = v9;
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("type")));
    v12 = (unsigned int)objc_msgSend(CFSTR("Subscribe"), "isEqualToString:", v11);
    objc_release(v11);
    objc_release(v10);
    if ( !v12 )
      goto LABEL_7;
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServerManager indexManager](self, "indexManager"));
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("host")));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWServerIndexManager uuidForHost:](v13, "uuidForHost:", v14));
    objc_release(v14);
    objc_release(v13);
    if ( !v15
      || (v16 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable")),
          v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v16, "objectForKeyedSubscript:", v15)),
          objc_release(v16),
          objc_release(v15),
          !v8) )
    {
LABEL_7:
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("title")));
      objc_release(v17);
      if ( v17 )
      {
        v18 = objc_retainAutoreleasedReturnValue(-[DLWServerManager indexManager](self, "indexManager"));
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("title")));
        v20 = objc_retainAutoreleasedReturnValue(-[DLWServerIndexManager uuidForTitle:](v18, "uuidForTitle:", v19));
        objc_release(v19);
        objc_release(v18);
        if ( v20
          && (v21 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults")),
              v22 = (unsigned int)objc_msgSend(
                                    v21,
                                    "boolForKey:",
                                    CFSTR("group.com.liguangming.OverwriteSameRemarkServer")),
              objc_release(v21),
              v22) )
        {
          v23 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
          v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v23, "objectForKeyedSubscript:", v20));
          objc_release(v23);
        }
        else
        {
          v8 = 0;
        }
        objc_release(v20);
      }
      else
      {
        v8 = 0;
      }
    }
  }
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}
