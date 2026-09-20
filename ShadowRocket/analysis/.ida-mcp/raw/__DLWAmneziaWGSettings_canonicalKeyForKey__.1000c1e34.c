// +[DLWAmneziaWGSettings canonicalKeyForKey:] @ 0x1000c1e34
id __cdecl +[DLWAmneziaWGSettings canonicalKeyForKey:](id a1, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x0
  id v5; // x21
  void *v6; // x22
  void *v7; // x20

  v3 = objc_retain(a3);
  v4 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v3, v4) & 1) != 0 )
  {
    if ( qword_1008015B0 != -1 )
      sub_10052134C();
    v5 = objc_retain((id)qword_1008015A8);
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "lowercaseString"));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKeyedSubscript:", v6));
    objc_release(v5);
    objc_release(v6);
  }
  else
  {
    v7 = 0;
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v7);
}
