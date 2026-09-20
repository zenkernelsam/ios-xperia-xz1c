// +[DLWAmneziaWGSettings settingsWithString:] @ 0x1000c2154
id __cdecl +[DLWAmneziaWGSettings settingsWithString:](id a1, SEL a2, id a3)
{
  id v4; // x21
  NSCharacterSet *v5; // x22
  void *v6; // x20
  void *v7; // x21
  NSArray *v8; // x23
  __int64 v9; // x0
  NSArray *v10; // x0
  NSDictionary *v11; // x0
  NSDictionary *v12; // x22
  id v13; // x0
  NSDictionary *v14; // x2
  void *v15; // x19
  _QWORD v17[9]; // [xsp+0h] [xbp-80h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSCharacterSet whitespaceAndNewlineCharacterSet](
           &OBJC_CLASS___NSCharacterSet,
           "whitespaceAndNewlineCharacterSet"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "stringByTrimmingCharactersInSet:", v5));
  objc_release(v4);
  objc_release(v5);
  if ( (unsigned int)objc_msgSend(v6, "hasPrefix:", CFSTR("{")) )
  {
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "dataUsingEncoding:", 4));
    v8 = (NSArray *)objc_retainAutoreleasedReturnValue(
                      +[NSJSONSerialization JSONObjectWithData:options:error:](
                        &OBJC_CLASS___NSJSONSerialization,
                        "JSONObjectWithData:options:error:",
                        v7,
                        0,
                        0));
    v9 = objc_opt_class(&OBJC_CLASS___NSDictionary);
    if ( (objc_opt_isKindOfClass(v8, v9) & 1) != 0 )
      v10 = v8;
    else
      v10 = 0;
    v11 = objc_retain(v10);
    goto LABEL_10;
  }
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "componentsSeparatedByString:", CFSTR(",")));
  if ( objc_msgSend(v7, "count") == (void *)9
    && ((unsigned int)objc_msgSend(v6, "characterAtIndex:", 0) - 48 < 0xA
     || (unsigned int)objc_msgSend(v6, "hasPrefix:", CFSTR(","))) )
  {
    v17[0] = CFSTR("jc");
    v17[1] = CFSTR("jmin");
    v17[2] = CFSTR("jmax");
    v17[3] = CFSTR("s1");
    v17[4] = CFSTR("s2");
    v17[5] = CFSTR("h1");
    v17[6] = CFSTR("h2");
    v17[7] = CFSTR("h3");
    v17[8] = CFSTR("h4");
    v8 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v17, 9));
    v11 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:",
              v7,
              v8));
LABEL_10:
    v12 = v11;
    objc_release(v8);
    goto LABEL_12;
  }
  v12 = 0;
LABEL_12:
  objc_release(v7);
  v13 = objc_alloc((Class)a1);
  if ( v12 )
    v14 = v12;
  else
    v14 = (NSDictionary *)__NSDictionary0__;
  v15 = objc_msgSend(v13, "initWithDictionary:", v14);
  objc_release(v12);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v15);
}
