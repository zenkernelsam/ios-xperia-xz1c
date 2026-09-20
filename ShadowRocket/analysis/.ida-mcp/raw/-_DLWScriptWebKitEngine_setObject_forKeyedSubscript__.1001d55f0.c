// -[DLWScriptWebKitEngine setObject:forKeyedSubscript:] @ 0x1001d55f0
void __cdecl -[DLWScriptWebKitEngine setObject:forKeyedSubscript:](DLWScriptWebKitEngine *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  NSMutableDictionary *v8; // x0
  NSMutableDictionary *v9; // x21

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptWebKitEngine injectedValues](self, "injectedValues"));
  v9 = v8;
  if ( v6 )
    -[NSMutableDictionary setObject:forKeyedSubscript:](v8, "setObject:forKeyedSubscript:", v6, v7);
  else
    -[NSMutableDictionary removeObjectForKey:](v8, "removeObjectForKey:", v7);
  objc_release(v7);
  objc_release(v9);
  objc_release(v6);
}
