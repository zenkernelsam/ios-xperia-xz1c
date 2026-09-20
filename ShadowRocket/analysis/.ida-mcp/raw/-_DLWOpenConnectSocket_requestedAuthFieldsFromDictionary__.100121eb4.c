// -[DLWOpenConnectSocket requestedAuthFieldsFromDictionary:] @ 0x100121eb4
id __cdecl -[DLWOpenConnectSocket requestedAuthFieldsFromDictionary:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x21
  void *v6; // x22

  v4 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket authFormFromDictionary:](self, "authFormFromDictionary:", a3));
  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableSet set](&OBJC_CLASS___NSMutableSet, "set"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("input")));
  -[DLWOpenConnectSocket addAuthFieldNamesFromObject:toSet:](self, "addAuthFieldNamesFromObject:toSet:", v6, v5);
  objc_release(v6);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
