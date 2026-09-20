// -[DLWScriptItem eventName] @ 0x10000678c
id __cdecl -[DLWScriptItem eventName](DLWScriptItem *self, SEL a2)
{
  NSDictionary *v2; // x19
  __CFString *v3; // x0
  __CFString *v4; // x20
  __CFString *v5; // x21
  __CFString *v6; // x0

  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
  v3 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("event-name")));
  v4 = v3;
  if ( v3 )
    v5 = v3;
  else
    v5 = &stru_100735290;
  v6 = objc_retainAutoreleaseReturnValue(v5);
  objc_release(v4);
  objc_release(v2);
  return v5;
}
