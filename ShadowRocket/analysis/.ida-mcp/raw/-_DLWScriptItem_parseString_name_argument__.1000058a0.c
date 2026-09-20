// -[DLWScriptItem parseString:name:argument:] @ 0x1000058a0
id __cdecl -[DLWScriptItem parseString:name:argument:](DLWScriptItem *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x23
  __int64 v11; // x1
  void *v12; // x21
  void *v13; // x24

  v8 = objc_retain(a3);
  v9 = objc_retain(a5);
  v10 = objc_retain(a4);
  v12 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v11);
  -[DLWScriptItem parseWithMap:string:](self, "parseWithMap:string:", v12, v8);
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKeyedSubscript:", CFSTR("type")));
  objc_release(v13);
  if ( v13 )
    objc_msgSend(v12, "setObject:forKeyedSubscript:", v10, CFSTR("name"));
  else
    -[DLWScriptItem parseWithMap:string:name:](self, "parseWithMap:string:name:", v12, v8, v10);
  objc_release(v10);
  if ( v9 && objc_msgSend(v9, "length") )
    objc_msgSend(v12, "setObject:forKeyedSubscript:", v9, CFSTR("argument"));
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v12);
}
