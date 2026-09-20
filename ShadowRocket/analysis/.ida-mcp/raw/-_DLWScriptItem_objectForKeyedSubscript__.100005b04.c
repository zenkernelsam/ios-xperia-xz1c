// -[DLWScriptItem objectForKeyedSubscript:] @ 0x100005b04
id __cdecl -[DLWScriptItem objectForKeyedSubscript:](DLWScriptItem *self, SEL a2, id a3)
{
  id v4; // x20
  NSDictionary *v5; // x19
  id v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKey:](v5, "objectForKey:", v4));
  objc_release(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
