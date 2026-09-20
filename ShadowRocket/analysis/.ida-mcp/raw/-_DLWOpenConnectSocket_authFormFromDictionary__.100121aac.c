// -[DLWOpenConnectSocket authFormFromDictionary:] @ 0x100121aac
id __cdecl -[DLWOpenConnectSocket authFormFromDictionary:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  void *v4; // x20
  id v5; // x21
  void *v6; // x20
  id v7; // x22
  void *v8; // x20
  id v9; // x19

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "objectForKeyedSubscript:", CFSTR("config-auth")));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket firstDictionaryFromObject:](self, "firstDictionaryFromObject:", v4));
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKeyedSubscript:", CFSTR("auth")));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket firstDictionaryFromObject:](self, "firstDictionaryFromObject:", v6));
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "objectForKeyedSubscript:", CFSTR("form")));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket firstDictionaryFromObject:](self, "firstDictionaryFromObject:", v8));
  objc_release(v8);
  objc_release(v7);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v9);
}
