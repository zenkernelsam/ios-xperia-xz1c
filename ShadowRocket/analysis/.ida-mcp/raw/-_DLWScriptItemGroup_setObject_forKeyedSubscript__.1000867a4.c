// -[DLWScriptItemGroup setObject:forKeyedSubscript:] @ 0x1000867a4
void __cdecl -[DLWScriptItemGroup setObject:forKeyedSubscript:](DLWScriptItemGroup *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  NSMutableDictionary *dic; // x0

  v6 = objc_retain(a3);
  v7 = objc_retain(objc_retain(a4));
  if ( v7 )
  {
    dic = self->_dic;
    if ( v6 )
      -[NSMutableDictionary setObject:forKeyedSubscript:](dic, "setObject:forKeyedSubscript:", v6, v7);
    else
      -[NSMutableDictionary removeObjectForKey:](dic, "removeObjectForKey:", v7);
  }
  objc_release(v7);
  objc_release(v7);
  objc_release(v6);
}
