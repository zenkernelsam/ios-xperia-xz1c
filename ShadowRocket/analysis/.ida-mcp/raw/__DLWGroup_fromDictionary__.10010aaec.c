// +[DLWGroup fromDictionary:] @ 0x10010aaec
id __cdecl +[DLWGroup fromDictionary:](id a1, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x1
  void *v5; // x20
  void *v6; // x21
  const __CFString *v7; // x0
  __CFString *v8; // x21
  const __CFString *v9; // x2
  void *v10; // x21
  void *v11; // x21
  void *v12; // x0
  void *v13; // x21
  void *v14; // x2
  void *v15; // x21
  void *v16; // x22
  void *v17; // x21
  void *v18; // x22
  void *v19; // x21
  void *v20; // x22
  void *v21; // x21
  void *v22; // x22
  void *v23; // x21
  void *v24; // x21

  v3 = objc_retain(a3);
  v5 = (void *)objc_opt_new(&OBJC_CLASS___DLWGroup, v4);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("name")));
  objc_msgSend(v5, "setName:", v6);
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("selected")));
  v8 = (__CFString *)v7;
  if ( v7 )
    v9 = v7;
  else
    v9 = &stru_100735290;
  objc_msgSend(v5, "setSelected:", v9);
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("regex")));
  objc_msgSend(v5, "setRegex:", v10);
  objc_release(v10);
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("time")));
  objc_msgSend(v11, "doubleValue");
  objc_msgSend(v5, "setTime:");
  objc_release(v11);
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("items")));
  v13 = v12;
  if ( v12 )
    v14 = v12;
  else
    v14 = (void *)__NSArray0__;
  objc_msgSend(v5, "setItems:", v14);
  objc_release(v13);
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "selected"));
  v16 = objc_msgSend(v15, "length");
  objc_release(v15);
  if ( v16 == (void *)32 )
  {
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "selected"));
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "uppercaseString"));
    objc_msgSend(v5, "setSelected:", v18);
    objc_release(v18);
    objc_release(v17);
  }
  v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "items"));
  v20 = objc_msgSend(v19, "count");
  objc_release(v19);
  if ( v20 )
  {
    v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "items"));
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "valueForKey:", CFSTR("uppercaseString")));
    objc_msgSend(v5, "setItems:", v22);
    objc_release(v22);
    objc_release(v21);
  }
  v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("speedTest")));
  objc_release(v23);
  if ( v23 )
  {
    v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("speedTest")));
    objc_msgSend(v5, "setSpeedTest:", objc_msgSend(v24, "boolValue"));
    objc_release(v24);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
