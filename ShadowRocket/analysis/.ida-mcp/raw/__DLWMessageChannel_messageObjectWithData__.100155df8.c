// +[DLWMessageChannel messageObjectWithData:] @ 0x100155df8
id __cdecl +[DLWMessageChannel messageObjectWithData:](id a1, SEL a2, id a3)
{
  id v3; // x19
  id v4; // x20
  __int64 v5; // x0
  id v6; // x22
  void *v7; // x23
  void *v8; // x24
  void *v9; // x0
  bool v10; // zf
  void *v11; // x0
  id v12; // x21
  id v13; // x0
  __int64 v15; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retain(a3);
  if ( objc_msgSend(v3, "length") )
  {
    v4 = objc_retainAutoreleasedReturnValue(
           +[NSKeyedUnarchiver safe_unarchiveObjectWithData:](
             &OBJC_CLASS___NSKeyedUnarchiver,
             "safe_unarchiveObjectWithData:",
             v3));
    v5 = objc_opt_class(&OBJC_CLASS___NSDictionary);
    if ( (objc_opt_isKindOfClass(v4, v5) & 1) != 0 )
    {
      v6 = objc_retain(v4);
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("version")));
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("payload")));
      v9 = objc_msgSend(v7, "unsignedIntegerValue");
      if ( v8 )
        v10 = v9 == (void *)1;
      else
        v10 = 0;
      if ( v10 )
        v11 = v8;
      else
        v11 = v6;
      v12 = objc_retain(v11);
      objc_release(v8);
      objc_release(v7);
    }
    else
    {
      v15 = 0;
      v13 = objc_retainAutoreleasedReturnValue(
              +[NSJSONSerialization JSONObjectWithData:options:error:](
                &OBJC_CLASS___NSJSONSerialization,
                "JSONObjectWithData:options:error:",
                v3,
                4,
                &v15));
      v6 = v13;
      if ( !v13 )
        v13 = v4;
      v12 = objc_retain(v13);
    }
    objc_release(v6);
    objc_release(v4);
  }
  else
  {
    v12 = 0;
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v12);
}
