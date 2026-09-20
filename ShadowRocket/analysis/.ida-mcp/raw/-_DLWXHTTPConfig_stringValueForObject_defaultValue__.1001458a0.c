// -[DLWXHTTPConfig stringValueForObject:defaultValue:] @ 0x1001458a0
id __cdecl -[DLWXHTTPConfig stringValueForObject:defaultValue:](DLWXHTTPConfig *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  __CFString *v6; // x20
  __int64 v7; // x0
  __CFString *v8; // x0
  __int64 v9; // x0
  NSCharacterSet *v10; // x21
  __CFString *v11; // x22
  __CFString *v12; // x0
  __CFString *v13; // x21
  __CFString *v14; // x0

  v5 = objc_retain(a3);
  v6 = (__CFString *)objc_retain(a4);
  v7 = objc_opt_class(&OBJC_CLASS___NSNumber);
  if ( (objc_opt_isKindOfClass(v5, v7) & 1) != 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "stringValue"));
LABEL_12:
    v13 = v8;
    goto LABEL_13;
  }
  v9 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v5, v9) & 1) == 0 )
  {
    if ( v6 )
      v14 = v6;
    else
      v14 = &stru_100735290;
    v8 = objc_retain(v14);
    goto LABEL_12;
  }
  v10 = objc_retainAutoreleasedReturnValue(
          +[NSCharacterSet whitespaceAndNewlineCharacterSet](
            &OBJC_CLASS___NSCharacterSet,
            "whitespaceAndNewlineCharacterSet"));
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "stringByTrimmingCharactersInSet:", v10));
  objc_release(v10);
  if ( -[__CFString length](v11, "length") )
    v12 = v11;
  else
    v12 = v6;
  v13 = objc_retain(v12);
  objc_release(v11);
LABEL_13:
  objc_release(v6);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v13);
}
