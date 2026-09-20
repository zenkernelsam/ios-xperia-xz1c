// -[DLWScriptItem toggle] @ 0x100005ec8
void __cdecl -[DLWScriptItem toggle](DLWScriptItem *self, SEL a2)
{
  NSDictionary *v3; // x20
  void *v4; // x21
  const __CFString *v5; // x2

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
  v4 = -[NSDictionary mutableCopy](v3, "mutableCopy");
  objc_release(v3);
  if ( -[DLWScriptItem isEnabled](self, "isEnabled") )
    v5 = CFSTR("0");
  else
    v5 = CFSTR("1");
  objc_msgSend(v4, "setObject:forKeyedSubscript:", v5, CFSTR("enable"));
  -[DLWScriptItem setKv:](self, "setKv:", v4);
  objc_release(v4);
}
