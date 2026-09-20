// -[DLWScriptItem setObject:forKeyedSubscript:] @ 0x100005b70
void __cdecl -[DLWScriptItem setObject:forKeyedSubscript:](DLWScriptItem *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  NSDictionary *v8; // x22
  NSMutableDictionary *v9; // x0
  NSMutableDictionary *dict; // x8
  NSMutableDictionary *v11; // x0

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( !self->_dict )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
    v9 = (NSMutableDictionary *)-[NSDictionary mutableCopy](v8, "mutableCopy");
    dict = self->_dict;
    self->_dict = v9;
    objc_release(dict);
    objc_release(v8);
    -[DLWScriptItem setKv:](self, "setKv:", self->_dict);
  }
  v11 = self->_dict;
  if ( v6 )
    -[NSMutableDictionary setObject:forKeyedSubscript:](v11, "setObject:forKeyedSubscript:", v6, v7);
  else
    -[NSMutableDictionary removeObjectForKey:](v11, "removeObjectForKey:", v7);
  objc_release(v7);
  objc_release(v6);
}
