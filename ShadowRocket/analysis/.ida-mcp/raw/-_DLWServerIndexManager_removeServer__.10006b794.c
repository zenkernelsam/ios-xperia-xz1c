// -[DLWServerIndexManager removeServer:] @ 0x10006b794
void __cdecl -[DLWServerIndexManager removeServer:](DLWServerIndexManager *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  void *v6; // x22
  void *v7; // x21
  void *v8; // x22
  void *v9; // x23
  NSMutableDictionary *rdic; // x21
  void *v11; // x22
  void *v12; // x21
  NSMutableDictionary *v13; // x22
  void *v14; // x23
  void *v15; // x22
  NSMutableDictionary *sdic; // x22
  void *v17; // x23
  void *v18; // x22
  void *v19; // x22
  void *v20; // x23
  NSMutableDictionary *v21; // x22
  void *v22; // x23
  void *v23; // x22
  void *v24; // x23
  void *v25; // x22
  void *v26; // x23
  void *v27; // x24

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "title"));
  v6 = objc_msgSend(v5, "length");
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "title"));
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "uppercaseString"));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
    -[DLWServerIndexManager _removeServerNameIndexWithKey:uuid:](self, "_removeServerNameIndexWithKey:uuid:", v8, v9);
    objc_release(v9);
    objc_release(v8);
    objc_release(v7);
  }
  rdic = self->_rdic;
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
  v12 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](rdic, "objectForKeyedSubscript:", v11));
  objc_release(v11);
  if ( v12 )
  {
    v13 = self->_rdic;
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
    -[NSMutableDictionary removeObjectForKey:](v13, "removeObjectForKey:", v14);
    objc_release(v14);
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "host"));
    objc_release(v15);
    if ( v15 )
    {
      sdic = self->_sdic;
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
      -[NSMutableDictionary removeObjectForKey:](sdic, "removeObjectForKey:", v17);
      objc_release(v17);
    }
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "title"));
    objc_release(v18);
    if ( v18 )
    {
      v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "title"));
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
      -[DLWServerIndexManager _removeServerNameIndexWithKey:uuid:](
        self,
        "_removeServerNameIndexWithKey:uuid:",
        v19,
        v20);
      objc_release(v20);
      objc_release(v19);
    }
  }
  if ( (unsigned int)objc_msgSend(v4, "isSubscribe") )
  {
    v21 = self->_sdic;
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
    -[NSMutableDictionary removeObjectForKey:](v21, "removeObjectForKey:", v22);
    objc_release(v22);
    v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "title"));
    v24 = objc_msgSend(v23, "length");
    objc_release(v23);
    if ( !v24 )
    {
      v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "localizedDescription"));
      if ( objc_msgSend(v25, "length") )
      {
        v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v25, "uppercaseString"));
        v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
        -[DLWServerIndexManager _removeServerNameIndexWithKey:uuid:](
          self,
          "_removeServerNameIndexWithKey:uuid:",
          v26,
          v27);
        objc_release(v27);
        objc_release(v26);
      }
      objc_release(v25);
    }
  }
  objc_release(v12);
  objc_release(v4);
}
