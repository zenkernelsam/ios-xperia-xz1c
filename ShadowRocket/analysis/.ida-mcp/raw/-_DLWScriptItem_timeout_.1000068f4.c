// -[DLWScriptItem timeout] @ 0x1000068f4
unsigned __int64 __cdecl -[DLWScriptItem timeout](DLWScriptItem *self, SEL a2)
{
  NSDictionary *v2; // x20
  id v3; // x19
  unsigned __int64 v4; // x20
  unsigned int v5; // w0
  int v6; // w8

  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("timeout")));
  objc_release(v2);
  v4 = 10;
  if ( v3 )
  {
    v5 = (unsigned int)objc_msgSend(v3, "intValue");
    if ( v5 )
      v6 = v5;
    else
      v6 = 10;
    v4 = v6;
  }
  objc_release(v3);
  return v4;
}
