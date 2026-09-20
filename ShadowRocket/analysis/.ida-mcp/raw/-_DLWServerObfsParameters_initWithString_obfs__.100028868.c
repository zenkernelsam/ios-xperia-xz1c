// -[DLWServerObfsParameters initWithString:obfs:] @ 0x100028868
DLWServerObfsParameters *__cdecl -[DLWServerObfsParameters initWithString:obfs:](
        DLWServerObfsParameters *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x21
  DLWServerObfsParameters *v8; // x0
  DLWServerObfsParameters *v9; // x20
  id v10; // x22
  void *v11; // x0
  void *v12; // x23
  id v13; // x24
  __int64 v14; // x0
  DLWServerObfsParameters *v15; // x0
  NSString *v16; // x0
  NSString *host; // x8
  DLWServerObfsParameters *v18; // x0

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = -[DLWServerObfsParameters init](self, "init");
  v9 = v8;
  if ( v8 )
  {
    objc_storeStrong((id *)&v8->_obfs, a4);
    v10 = objc_retainAutoreleasedReturnValue((id)sub_1000289F4(v6));
    if ( objc_msgSend(v10, "length") && ((unsigned int)objc_msgSend(v10, "isEqualToString:", CFSTR("{}")) & 1) == 0 )
    {
      if ( (unsigned int)objc_msgSend(v10, "hasPrefix:", CFSTR("{"))
        && ((unsigned int)objc_msgSend(v10, "hasSuffix:", CFSTR("}")) & 1) != 0 )
      {
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "dataUsingEncoding:", 4));
        if ( v11 )
        {
          v12 = v11;
          v13 = objc_retainAutoreleasedReturnValue(
                  +[NSJSONSerialization JSONObjectWithData:options:error:](
                    &OBJC_CLASS___NSJSONSerialization,
                    "JSONObjectWithData:options:error:",
                    v11,
                    0,
                    0));
          v14 = objc_opt_class(&OBJC_CLASS___NSDictionary);
          if ( (objc_opt_isKindOfClass(v13, v14) & 1) != 0 )
            -[DLWServerObfsParameters parseDictionary:](v9, "parseDictionary:", v13);
          objc_release(v13);
          objc_release(v12);
          objc_release(v10);
          goto LABEL_10;
        }
      }
      else
      {
        v16 = (NSString *)objc_msgSend(v10, "copy");
        host = v9->_host;
        v9->_host = v16;
        objc_release(host);
      }
    }
    v18 = objc_retain(v9);
    objc_release(v10);
    goto LABEL_13;
  }
LABEL_10:
  v15 = objc_retain(v9);
LABEL_13:
  objc_release(v7);
  objc_release(v6);
  objc_release(v9);
  return v9;
}
