// -[DLWServerManager selectServerWithName:] @ 0x10006e390
id __cdecl -[DLWServerManager selectServerWithName:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x19
  DLWServerIndexManager *v5; // x22
  id v6; // x21
  NSMutableDictionary *v7; // x23
  void *v8; // x22

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    os_unfair_lock_lock(&self->_lock);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager indexManager](self, "indexManager"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServerIndexManager uuidForTitle:](v5, "uuidForTitle:", v4));
    objc_release(v5);
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
      v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v6));
      objc_release(v7);
      if ( v8 )
        -[DLWServerManager _selectServer:](self, "_selectServer:", v8);
    }
    else
    {
      v8 = 0;
    }
    os_unfair_lock_unlock(&self->_lock);
    objc_release(v6);
  }
  else
  {
    v8 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}
