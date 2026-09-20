// -[DLWOpenConnectSocket configAuthTypeFromDictionary:] @ 0x100121b9c
id __cdecl -[DLWOpenConnectSocket configAuthTypeFromDictionary:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  void *v4; // x20
  id v5; // x19
  void *v6; // x20
  __int64 v7; // x0
  void *v8; // x21
  id v9; // x0

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "objectForKeyedSubscript:", CFSTR("config-auth")));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket firstDictionaryFromObject:](self, "firstDictionaryFromObject:", v4));
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKeyedSubscript:", CFSTR("type")));
  v7 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v6, v7) & 1) != 0 )
    v8 = v6;
  else
    v8 = 0;
  v9 = objc_retainAutoreleaseReturnValue(v8);
  objc_release(v6);
  objc_release(v5);
  return v8;
}
