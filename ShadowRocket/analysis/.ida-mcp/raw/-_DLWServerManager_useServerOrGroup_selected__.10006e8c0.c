// -[DLWServerManager useServerOrGroup:selected:] @ 0x10006e8c0
void __cdecl -[DLWServerManager useServerOrGroup:selected:](DLWServerManager *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w21
  id v6; // x20
  __int64 v7; // x0
  __int64 v8; // x0
  id v9; // x0
  void *v10; // x8
  NSMutableDictionary *v11; // x21

  v4 = a4;
  v6 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  if ( v6
    && ((v7 = objc_opt_class(&OBJC_CLASS___DLWServer), (objc_opt_isKindOfClass(v6, v7) & 1) != 0)
     || (v8 = objc_opt_class(&OBJC_CLASS___DLWGroup), (objc_opt_isKindOfClass(v6, v8) & 1) != 0)) )
  {
    -[DLWServerManager setServerOrGroup:](self, "setServerOrGroup:", v6);
    if ( v4 )
    {
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uuid"));
      v10 = (void *)qword_100801478;
      qword_100801478 = (__int64)v9;
      objc_release(v10);
      v11 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v11, "setObject:forKeyedSubscript:", v6, CFSTR("PROXY"));
      objc_release(v11);
    }
  }
  else
  {
    -[DLWServerManager setServerOrGroup:](self, "setServerOrGroup:", 0);
  }
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v6);
}
