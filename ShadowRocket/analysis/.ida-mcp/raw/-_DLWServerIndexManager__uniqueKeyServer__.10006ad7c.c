// -[DLWServerIndexManager _uniqueKeyServer:] @ 0x10006ad7c
void __cdecl -[DLWServerIndexManager _uniqueKeyServer:](DLWServerIndexManager *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  void *v6; // x0
  void *v7; // x20
  void *v8; // x21
  void *v9; // x24
  NSMutableDictionary *rdic; // x23
  void *v11; // x25
  void *v12; // x23
  __int64 v13; // x1
  NSMutableDictionary *v14; // x25
  void *v15; // x26
  __int64 v16; // x1
  void *v17; // x25
  void *v18; // x26
  unsigned __int8 v19; // w27
  NSString *v20; // x25
  __int64 v21; // x28
  NSString *v22; // x27
  void *v23; // x27
  NSString *v24; // x26
  __int64 v25; // x1
  void *v26; // x26
  void *v27; // x24
  void *v28; // x25
  void *v29; // x25
  void *v30; // x25
  NSMutableDictionary *sdic; // x22
  void *v32; // x26
  void *v33; // x25
  NSMutableDictionary *v34; // x22
  void *v35; // x25

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "title"));
  if ( objc_msgSend(v5, "length") )
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "title"));
  else
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "localizedDescription"));
  v7 = v6;
  objc_release(v5);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "uppercaseString"));
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKey:](self->_ndic, "objectForKey:", v8));
    rdic = self->_rdic;
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
    v12 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](rdic, "objectForKeyedSubscript:", v11));
    objc_release(v11);
    if ( !v12 )
    {
      v12 = (void *)objc_opt_new(&OBJC_CLASS___DLWServerRelationIndex, v13);
      v14 = self->_rdic;
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v14, "setObject:forKeyedSubscript:", v12, v15);
      objc_release(v15);
    }
    objc_msgSend(v12, "setTitle:", v8);
    if ( v9 )
    {
      if ( self->_renamesOnConflict )
      {
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "uuid"));
        v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
        v19 = (unsigned __int8)objc_msgSend(v17, "isEqualToString:", v18);
        objc_release(v18);
        objc_release(v17);
        if ( (v19 & 1) == 0 )
        {
          v20 = 0;
          LODWORD(v21) = 1;
          do
          {
            v22 = v20;
            v21 = (unsigned int)(v21 + 1);
            v20 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@-%d"), v8, v21));
            objc_release(v22);
            v23 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKey:](self->_ndic, "objectForKey:", v20));
            objc_release(v23);
          }
          while ( v23 );
          objc_msgSend(v12, "setTitle:", v20);
          v24 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@-%d"), v7, v21));
          objc_msgSend(v4, "setTitle:", v24);
          objc_release(v24);
          v26 = (void *)objc_opt_new(&OBJC_CLASS___DLWServerNameIndex, v25);
          objc_release(v9);
          v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
          objc_msgSend(v26, "setUuid:", v27);
          objc_release(v27);
          objc_msgSend(v26, "setIsSubscribe:", 0);
          -[NSMutableDictionary setObject:forKeyedSubscript:](self->_ndic, "setObject:forKeyedSubscript:", v26, v20);
          objc_release(v20);
          v9 = v26;
        }
      }
    }
    else
    {
      v9 = (void *)objc_opt_new(&OBJC_CLASS___DLWServerNameIndex, v16);
      v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
      objc_msgSend(v9, "setUuid:", v28);
      objc_release(v28);
      objc_msgSend(v9, "setIsSubscribe:", 0);
      -[NSMutableDictionary setObject:forKeyedSubscript:](self->_ndic, "setObject:forKeyedSubscript:", v9, v8);
    }
    if ( (unsigned int)objc_msgSend(v4, "isSubscribe") )
    {
      v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
      objc_msgSend(v12, "setHost:", v29);
      objc_release(v29);
      v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
      sdic = self->_sdic;
      v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
      -[NSMutableDictionary setObject:forKeyedSubscript:](sdic, "setObject:forKeyedSubscript:", v30, v32);
      objc_release(v32);
      objc_release(v30);
      if ( v9 )
        objc_msgSend(v9, "setIsSubscribe:", 1);
    }
    else
    {
      v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "host"));
      objc_release(v33);
      if ( v33 )
      {
        v34 = self->_sdic;
        v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "host"));
        -[NSMutableDictionary removeObjectForKey:](v34, "removeObjectForKey:", v35);
        objc_release(v35);
        objc_msgSend(v12, "setHost:", 0);
      }
    }
    objc_release(v12);
    objc_release(v9);
  }
  objc_release(v8);
  objc_release(v7);
  objc_release(v4);
}
