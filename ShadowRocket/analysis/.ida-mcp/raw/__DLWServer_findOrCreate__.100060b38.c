// +[DLWServer findOrCreate:] @ 0x100060b38
id __cdecl +[DLWServer findOrCreate:](id a1, SEL a2, id a3)
{
  id v3; // x19
  id v4; // x21
  DLWServer *v5; // x20
  void *v6; // x21
  void *v7; // x22
  __int64 v8; // x0
  char isKindOfClass; // w23
  void *v10; // x21
  NSDate *v11; // x22
  void *v12; // x23
  DLWServer *v13; // x21
  __int64 v14; // x0
  char v15; // w22
  void *v16; // x22
  NSDate *v17; // x21
  NSDate *v18; // x22
  void *v19; // x23
  void *v20; // x0
  void *v21; // x22
  void *v22; // x23
  void *v23; // x24
  void *v24; // x22
  void *v25; // x0
  void *v26; // x22
  NSString *v27; // x23
  NSUInteger v28; // x24
  void *v30; // x22

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "serverForDictionary:", v3));
  objc_release(v4);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("updated")));
    objc_release(v6);
    if ( !v6 )
    {
LABEL_5:
      -[DLWServer setValuesForKeysWithDictionary:](v5, "setValuesForKeysWithDictionary:", v3);
LABEL_11:
      v13 = v5;
      goto LABEL_12;
    }
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("updated")));
    v8 = objc_opt_class(&OBJC_CLASS___NSDate);
    isKindOfClass = objc_opt_isKindOfClass(v7, v8);
    objc_release(v7);
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("updated")));
    if ( (isKindOfClass & 1) != 0 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWServer updated](v5, "updated"));
      v12 = objc_msgSend(v10, "compare:", v11);
      objc_release(v11);
      objc_release(v10);
      v13 = v5;
      if ( v12 == (void *)1 )
        goto LABEL_5;
    }
    else
    {
      v14 = objc_opt_class(&OBJC_CLASS___NSNumber);
      v15 = objc_opt_isKindOfClass(v10, v14);
      objc_release(v10);
      v13 = v5;
      if ( (v15 & 1) != 0 )
      {
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("updated")));
        objc_msgSend(v16, "doubleValue");
        v17 = objc_retainAutoreleasedReturnValue(+[NSDate dateWithTimeIntervalSince1970:](&OBJC_CLASS___NSDate, "dateWithTimeIntervalSince1970:"));
        objc_release(v16);
        v18 = objc_retainAutoreleasedReturnValue(-[DLWServer updated](v5, "updated"));
        v19 = -[NSDate compare:](v17, "compare:", v18);
        objc_release(v18);
        if ( v19 == (void *)1 )
          -[DLWServer setValuesForKeysWithDictionary:](v5, "setValuesForKeysWithDictionary:", v3);
        objc_release(v17);
        goto LABEL_11;
      }
    }
  }
  else
  {
    v13 = -[DLWServer initWithDictionary:](objc_alloc(&OBJC_CLASS___DLWServer), "initWithDictionary:", v3);
  }
LABEL_12:
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("$title")));
  if ( v20 )
  {
    v21 = v20;
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("$title")));
    v23 = objc_msgSend(v22, "length");
    objc_release(v22);
    objc_release(v21);
    if ( v23 )
    {
      v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("$title")));
      -[DLWServer setTitle:](v13, "setTitle:", v24);
      objc_release(v24);
    }
  }
  v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("$host")));
  if ( v25 )
  {
    v26 = v25;
    v27 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v13, "host"));
    v28 = -[NSString length](v27, "length");
    objc_release(v27);
    objc_release(v26);
    if ( !v28 )
    {
      v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("$host")));
      -[DLWServer setHost:](v13, "setHost:", v30);
      objc_release(v30);
      if ( v5 )
        goto LABEL_19;
      goto LABEL_18;
    }
  }
  if ( !v5 )
LABEL_18:
    -[DLWServer save](v13, "save");
LABEL_19:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v13);
}
