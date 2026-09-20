// -[DLWScriptItem isDns] @ 0x10000644c
bool __cdecl -[DLWScriptItem isDns](DLWScriptItem *self, SEL a2)
{
  NSDictionary *v2; // x19
  id v3; // x20
  unsigned __int8 v4; // w21

  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("type")));
  v4 = (unsigned __int8)objc_msgSend(v3, "isEqualToString:", CFSTR("dns"));
  objc_release(v3);
  objc_release(v2);
  return v4;
}
