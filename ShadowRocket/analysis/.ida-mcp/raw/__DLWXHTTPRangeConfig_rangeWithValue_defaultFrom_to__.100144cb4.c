// +[DLWXHTTPRangeConfig rangeWithValue:defaultFrom:to:] @ 0x100144cb4
// local variable allocation has failed, the output may be wrong!
id __cdecl +[DLWXHTTPRangeConfig rangeWithValue:defaultFrom:to:](
        id a1,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned int a5)
{
  void *v5; // x21
  void *v6; // x22
  id v8; // x19
  __int64 v9; // x0
  void *v10; // x2
  id v11; // x0
  void *v12; // x3
  __int64 v13; // x0
  NSCharacterSet *v14; // x22
  void *v15; // x21
  void *v16; // x22
  void *v17; // x23
  void *v18; // x24
  void *v19; // x25
  void *v20; // x20
  void *v22; // x0

  v5 = *(void **)&a5;
  v6 = *(void **)&a4;
  v8 = objc_retain(a3);
  v9 = objc_opt_class(&OBJC_CLASS___NSNumber);
  if ( (objc_opt_isKindOfClass(v8, v9) & 1) != 0 )
  {
    v10 = objc_msgSend(v8, "unsignedIntValue");
    v11 = a1;
    v12 = v10;
LABEL_8:
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "rangeWithFrom:to:", v10, v12));
    goto LABEL_9;
  }
  v13 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v8, v13) & 1) == 0 || !objc_msgSend(v8, "length") )
  {
    v11 = a1;
    v10 = v6;
    v12 = v5;
    goto LABEL_8;
  }
  v14 = objc_retainAutoreleasedReturnValue(
          +[NSCharacterSet whitespaceAndNewlineCharacterSet](
            &OBJC_CLASS___NSCharacterSet,
            "whitespaceAndNewlineCharacterSet"));
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "stringByTrimmingCharactersInSet:", v14));
  objc_release(v14);
  v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "componentsSeparatedByString:", CFSTR("-")));
  if ( objc_msgSend(v16, "count") == (void *)2 )
  {
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "objectAtIndexedSubscript:", 0));
    v18 = objc_msgSend(v17, "integerValue");
    v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "objectAtIndexedSubscript:", 1));
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "rangeWithFrom:to:", v18, objc_msgSend(v19, "integerValue")));
    objc_release(v19);
    objc_release(v17);
  }
  else
  {
    v22 = objc_msgSend(v15, "integerValue");
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "rangeWithFrom:to:", v22, v22));
  }
  objc_release(v16);
  objc_release(v15);
LABEL_9:
  objc_release(v8);
  return objc_autoreleaseReturnValue(v20);
}
