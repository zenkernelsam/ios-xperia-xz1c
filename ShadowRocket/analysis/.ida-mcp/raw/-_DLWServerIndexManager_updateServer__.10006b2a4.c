// -[DLWServerIndexManager updateServer:] @ 0x10006b2a4
void __cdecl -[DLWServerIndexManager updateServer:](DLWServerIndexManager *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *rdic; // x20
  void *v6; // x23
  void *v7; // x21
  void *v8; // x20
  __int64 v9; // x1
  void *v10; // x23
  void *v11; // x24
  unsigned __int8 v12; // w25
  void *v13; // x23
  NSMutableDictionary *sdic; // x23
  void *v15; // x24
  void *v16; // x23
  void *v17; // x23
  NSMutableDictionary *v18; // x24
  void *v19; // x25
  void *v20; // x23
  void *v21; // x0
  NSMutableDictionary *v22; // x23
  void *v23; // x24
  void *v24; // x23
  void *v25; // x23
  void *v26; // x23
  NSMutableDictionary *v27; // x24
  void *v28; // x25
  NSMutableDictionary *v29; // x23
  void *v30; // x24
  void *v31; // x23
  void *v32; // x23
  void *v33; // x24
  NSMutableDictionary *ndic; // x23
  void *v35; // x24
  void *v36; // x23
  NSMutableDictionary *v37; // x23
  void *v38; // x24
  void *v39; // x23
  NSMutableDictionary *v40; // x22
  void *v41; // x23

  v4 = objc_retain(a3);
  rdic = self->_rdic;
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](rdic, "objectForKeyedSubscript:", v6));
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "title"));
  if ( (unsigned int)objc_msgSend(v4, "isSubscribe") )
  {
    if ( objc_msgSend(v8, "length") )
    {
      if ( v7 )
      {
LABEL_4:
        v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "host"));
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
        v12 = (unsigned __int8)objc_msgSend(v10, "isEqualToString:", v11);
        objc_release(v11);
        objc_release(v10);
        if ( (v12 & 1) != 0 )
          goto LABEL_15;
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "host"));
        objc_release(v13);
        if ( v13 )
        {
          sdic = self->_sdic;
          v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "host"));
          -[NSMutableDictionary removeObjectForKey:](sdic, "removeObjectForKey:", v15);
          objc_release(v15);
        }
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
        objc_release(v16);
        if ( v16 )
        {
          v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
          v18 = self->_sdic;
          v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v18, "setObject:forKeyedSubscript:", v17, v19);
          objc_release(v19);
          objc_release(v17);
        }
        v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
        objc_msgSend(v7, "setHost:", v20);
        v21 = v20;
        goto LABEL_14;
      }
    }
    else
    {
      v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "localizedDescription"));
      objc_release(v8);
      v8 = v24;
      if ( v7 )
        goto LABEL_4;
    }
    v7 = (void *)objc_opt_new(&OBJC_CLASS___DLWServerRelationIndex, v9);
    v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
    objc_msgSend(v7, "setHost:", v25);
    objc_release(v25);
    v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
    v27 = self->_sdic;
    v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v27, "setObject:forKeyedSubscript:", v26, v28);
    objc_release(v28);
    objc_release(v26);
    v29 = self->_rdic;
    v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v29, "setObject:forKeyedSubscript:", v7, v30);
    v21 = v30;
LABEL_14:
    objc_release(v21);
    goto LABEL_15;
  }
  v22 = self->_sdic;
  v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
  -[NSMutableDictionary removeObjectForKey:](v22, "removeObjectForKey:", v23);
  objc_release(v23);
  if ( !v7 )
  {
    if ( objc_msgSend(v8, "length") )
      goto LABEL_25;
    goto LABEL_26;
  }
  objc_msgSend(v7, "setHost:", 0);
LABEL_15:
  if ( objc_msgSend(v8, "length") )
  {
    if ( !v7 )
      goto LABEL_25;
    v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "title"));
    objc_release(v31);
    if ( !v31 )
      goto LABEL_25;
    v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "title"));
    v33 = objc_msgSend(v8, "caseInsensitiveCompare:", v32);
    objc_release(v32);
    if ( v33 )
    {
      ndic = self->_ndic;
      v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "title"));
      -[NSMutableDictionary removeObjectForKey:](ndic, "removeObjectForKey:", v35);
      objc_release(v35);
LABEL_25:
      -[DLWServerIndexManager _uniqueKeyServer:](self, "_uniqueKeyServer:", v4);
    }
  }
  else if ( v7 )
  {
    v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "title"));
    objc_release(v36);
    if ( v36 )
    {
      v37 = self->_ndic;
      v38 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "title"));
      -[NSMutableDictionary removeObjectForKey:](v37, "removeObjectForKey:", v38);
      objc_release(v38);
      v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "host"));
      objc_release(v39);
      if ( v39 )
      {
        objc_msgSend(v7, "setTitle:", 0);
      }
      else
      {
        v40 = self->_rdic;
        v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
        -[NSMutableDictionary removeObjectForKey:](v40, "removeObjectForKey:", v41);
        objc_release(v41);
      }
    }
  }
LABEL_26:
  objc_release(v8);
  objc_release(v7);
  objc_release(v4);
}
