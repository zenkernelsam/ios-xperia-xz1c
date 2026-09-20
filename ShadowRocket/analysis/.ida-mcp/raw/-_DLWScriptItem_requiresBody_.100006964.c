// -[DLWScriptItem requiresBody] @ 0x100006964
bool __cdecl -[DLWScriptItem requiresBody](DLWScriptItem *self, SEL a2)
{
  NSDictionary *v2; // x20
  id v3; // x19
  unsigned __int8 v4; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("requires-body")));
  objc_release(v2);
  if ( v3 )
  {
    if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("true")) & 1) != 0 )
      v4 = 1;
    else
      v4 = (unsigned __int8)objc_msgSend(v3, "isEqualToString:", CFSTR("1"));
  }
  else
  {
    v4 = 0;
  }
  objc_release(v3);
  return v4;
}
