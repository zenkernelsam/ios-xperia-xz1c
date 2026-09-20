// -[DLWScriptItem maxSize] @ 0x100006800
unsigned __int64 __cdecl -[DLWScriptItem maxSize](DLWScriptItem *self, SEL a2)
{
  NSDictionary *v2; // x20
  id v3; // x19
  unsigned __int64 v4; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("max-size")));
  objc_release(v2);
  if ( v3 )
  {
    if ( ((unsigned int)objc_msgSend(v3, "hasPrefix:", CFSTR("-")) & 1) != 0 )
      v4 = 0;
    else
      v4 = (int)objc_msgSend(v3, "intValue");
  }
  else
  {
    v4 = 0x20000;
  }
  objc_release(v3);
  return v4;
}
