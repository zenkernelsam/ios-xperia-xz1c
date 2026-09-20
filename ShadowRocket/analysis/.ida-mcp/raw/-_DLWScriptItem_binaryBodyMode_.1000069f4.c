// -[DLWScriptItem binaryBodyMode] @ 0x1000069f4
bool __cdecl -[DLWScriptItem binaryBodyMode](DLWScriptItem *self, SEL a2)
{
  NSDictionary *v3; // x21
  id v4; // x19
  NSDictionary *v5; // x20
  unsigned __int8 v6; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("binary-body-mode")));
  objc_release(v3);
  if ( v4
    || (v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv")),
        v4 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("binary-mode"))),
        objc_release(v5),
        v4) )
  {
    if ( ((unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("true")) & 1) != 0 )
      v6 = 1;
    else
      v6 = (unsigned __int8)objc_msgSend(v4, "isEqualToString:", CFSTR("1"));
  }
  else
  {
    v6 = 0;
  }
  objc_release(v4);
  return v6;
}
