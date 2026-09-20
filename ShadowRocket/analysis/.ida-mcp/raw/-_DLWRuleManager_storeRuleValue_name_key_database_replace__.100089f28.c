// -[DLWRuleManager storeRuleValue:name:key:database:replace:] @ 0x100089f28
bool __cdecl -[DLWRuleManager storeRuleValue:name:key:database:replace:](
        DLWRuleManager *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        bool a7)
{
  _BOOL4 v7; // w23
  id v11; // x24
  id v12; // x19
  id v13; // x20
  id v14; // x22
  id v15; // x21
  __int64 v16; // x0
  id v17; // x24
  const __CFString *v18; // x2
  unsigned __int8 v19; // w23

  v7 = a7;
  v11 = objc_retain(a3);
  v12 = objc_retain(a4);
  v13 = objc_retain(a5);
  v14 = objc_retain(a6);
  v15 = objc_retain(v11);
  v16 = objc_opt_class(&OBJC_CLASS___NSData);
  v17 = v15;
  if ( (objc_opt_isKindOfClass(v15, v16) & 1) == 0 )
  {
    v17 = objc_retainAutoreleasedReturnValue(
            +[NSKeyedArchiver safe_archivedDataWithRootObject:](
              &OBJC_CLASS___NSKeyedArchiver,
              "safe_archivedDataWithRootObject:",
              v15));
    objc_release(v15);
  }
  if ( v17 )
  {
    if ( v7 )
      v18 = CFSTR("insert or replace into rule(name, key, value)values(?,?,?)");
    else
      v18 = CFSTR("insert or ignore into rule(name, key, value)values(?,?,?)");
    v19 = (unsigned __int8)objc_msgSend(v14, "executeUpdate:", v18, v12, v13, v17);
  }
  else
  {
    v19 = !v7;
  }
  objc_release(v17);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  objc_release(v15);
  return v19;
}
