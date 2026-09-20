// -[DLWScriptItem skipProxy] @ 0x100005f4c
bool __cdecl -[DLWScriptItem skipProxy](DLWScriptItem *self, SEL a2)
{
  NSDictionary *v2; // x20
  id v3; // x19
  unsigned __int8 v4; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("skip-proxy")));
  objc_release(v2);
  if ( objc_msgSend(v3, "length") )
  {
    if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("1")) & 1) != 0 )
      v4 = 1;
    else
      v4 = (unsigned __int8)objc_msgSend(v3, "isEqualToString:", CFSTR("true"));
  }
  else
  {
    v4 = 0;
  }
  objc_release(v3);
  return v4;
}
