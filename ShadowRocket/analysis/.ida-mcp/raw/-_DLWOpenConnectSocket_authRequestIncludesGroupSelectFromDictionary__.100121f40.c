// -[DLWOpenConnectSocket authRequestIncludesGroupSelectFromDictionary:] @ 0x100121f40
bool __cdecl -[DLWOpenConnectSocket authRequestIncludesGroupSelectFromDictionary:](
        DLWOpenConnectSocket *self,
        SEL a2,
        id a3)
{
  DLWOpenConnectSocket *v3; // x19
  id v4; // x20
  void *v5; // x21
  void *v6; // x22

  v3 = self;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket authFormFromDictionary:](self, "authFormFromDictionary:", a3));
  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableSet set](&OBJC_CLASS___NSMutableSet, "set"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("select")));
  -[DLWOpenConnectSocket addAuthFieldNamesFromObject:toSet:](v3, "addAuthFieldNamesFromObject:toSet:", v6, v5);
  objc_release(v6);
  LOBYTE(v3) = (unsigned __int8)objc_msgSend(v5, "containsObject:", CFSTR("group_list"));
  objc_release(v5);
  objc_release(v4);
  return (char)v3;
}
