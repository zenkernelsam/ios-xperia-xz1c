// -[DLWScriptItem scriptUpdateInterval] @ 0x100006888
unsigned __int64 __cdecl -[DLWScriptItem scriptUpdateInterval](DLWScriptItem *self, SEL a2)
{
  NSDictionary *v2; // x20
  id v3; // x19
  unsigned __int64 v4; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("script-update-interval")));
  objc_release(v2);
  if ( v3 )
    v4 = (int)objc_msgSend(v3, "intValue");
  else
    v4 = 0;
  objc_release(v3);
  return v4;
}
