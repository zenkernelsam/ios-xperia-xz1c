// -[DLWServerManager serverWithId:] @ 0x10006f4b0
id __cdecl -[DLWServerManager serverWithId:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x22
  id v6; // x21
  __int64 v7; // x0
  id v8; // x22

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    os_unfair_lock_lock(&self->_lock);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
    objc_release(v5);
    if ( !v6
      || (v7 = objc_opt_class(&OBJC_CLASS___DLWGroup), (objc_opt_isKindOfClass(v6, v7) & 1) != 0)
      && (v8 = objc_retainAutoreleasedReturnValue(
                 -[DLWServerManager _proxyServerWithGroup:speedTest:depth:](
                   self,
                   "_proxyServerWithGroup:speedTest:depth:",
                   v6,
                   0,
                   5)),
          objc_release(v6),
          (v6 = v8) == 0) )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager _currentServer](self, "_currentServer"));
    }
    os_unfair_lock_unlock(&self->_lock);
  }
  else
  {
    v6 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
