// -[DLWSceneItem setObject:forKeyedSubscript:] @ 0x1000949dc
void __cdecl -[DLWSceneItem setObject:forKeyedSubscript:](DLWSceneItem *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  NSMutableDictionary *v8; // x0
  NSMutableDictionary *dict; // x8
  NSMutableDictionary *v10; // x0

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( !self->_dict )
  {
    v8 = (NSMutableDictionary *)-[NSDictionary mutableCopy](self->_meta, "mutableCopy");
    dict = self->_dict;
    self->_dict = v8;
    objc_release(dict);
    objc_storeStrong((id *)&self->_meta, self->_dict);
  }
  v10 = self->_dict;
  if ( v6 )
    -[NSMutableDictionary setObject:forKeyedSubscript:](v10, "setObject:forKeyedSubscript:", v6, v7);
  else
    -[NSMutableDictionary removeObjectForKey:](v10, "removeObjectForKey:", v7);
  objc_release(v7);
  objc_release(v6);
}
