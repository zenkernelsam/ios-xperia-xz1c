// -[DLWScriptItem isAvailable] @ 0x1000062dc
bool __cdecl -[DLWScriptItem isAvailable](DLWScriptItem *self, SEL a2)
{
  NSDictionary *v3; // x21
  id v4; // x19
  void *v5; // x21
  unsigned __int8 v6; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("type")));
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "allowedTypes"));
    v6 = (unsigned __int8)objc_msgSend(v5, "containsObject:", v4);
    objc_release(v5);
  }
  else
  {
    v6 = 0;
  }
  objc_release(v4);
  return v6;
}
