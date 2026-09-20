// -[DLWScriptItem initWithDictionary:] @ 0x100004dfc
DLWScriptItem *__cdecl -[DLWScriptItem initWithDictionary:](DLWScriptItem *self, SEL a2, id a3)
{
  id v4; // x19
  DLWScriptItem *v5; // x0
  DLWScriptItem *v6; // x20
  void *v7; // x21
  NSString *v8; // x0
  NSString *code; // x8

  v4 = objc_retain(a3);
  v5 = -[DLWScriptItem init](self, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWScriptItem setKv:](v5, "setKv:", v4);
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("code")));
    objc_release(v7);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("code")));
      code = v6->_code;
      v6->_code = v8;
      objc_release(code);
    }
  }
  objc_release(v4);
  return v6;
}
