// -[DLWServerObfsParameters initWithCoder:] @ 0x100028bd0
DLWServerObfsParameters *__cdecl -[DLWServerObfsParameters initWithCoder:](
        DLWServerObfsParameters *self,
        SEL a2,
        id a3)
{
  id v4; // x19
  DLWServerObfsParameters *v5; // x20
  __int64 v6; // x22
  __int64 v7; // x23
  __int64 v8; // x24
  __int64 v9; // x25
  NSSet *v10; // x21
  void *v11; // x22
  void *v12; // x23
  __CFString *v13; // x24
  __CFString *v14; // x25
  __CFString *v15; // x1
  __CFString *v16; // x1
  NSDictionary *v17; // x0
  NSDictionary *headers; // x8
  NSDictionary *v19; // x0
  NSDictionary *options; // x8

  v4 = objc_retain(a3);
  v5 = -[DLWServerObfsParameters init](self, "init");
  if ( v5 )
  {
    v6 = objc_opt_class(&OBJC_CLASS___NSDictionary);
    v7 = objc_opt_class(&OBJC_CLASS___NSArray);
    v8 = objc_opt_class(&OBJC_CLASS___NSString);
    v9 = objc_opt_class(&OBJC_CLASS___NSNumber);
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSSet setWithObjects:](
              &OBJC_CLASS___NSSet,
              "setWithObjects:",
              v6,
              v7,
              v8,
              v9,
              objc_opt_class(&OBJC_CLASS___NSNull),
              0));
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "decodeObjectOfClasses:forKey:", v10, CFSTR("headers")));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "decodeObjectOfClasses:forKey:", v10, CFSTR("options")));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "decodeObjectOfClass:forKey:", objc_opt_class(&OBJC_CLASS___NSString), CFSTR("host")));
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "decodeObjectOfClass:forKey:", objc_opt_class(&OBJC_CLASS___NSString), CFSTR("obfs")));
    if ( v13 )
      v15 = v13;
    else
      v15 = &stru_100735290;
    objc_storeStrong((id *)&v5->_host, v15);
    if ( v14 )
      v16 = v14;
    else
      v16 = &stru_100735290;
    objc_storeStrong((id *)&v5->_obfs, v16);
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(v5), "normalizedStringDictionary:", v11));
    headers = v5->_headers;
    v5->_headers = v17;
    objc_release(headers);
    v19 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(v5), "normalizedOptionsDictionary:", v12));
    options = v5->_options;
    v5->_options = v19;
    objc_release(options);
    objc_release(v14);
    objc_release(v13);
    objc_release(v12);
    objc_release(v11);
    objc_release(v10);
  }
  objc_release(v4);
  return v5;
}
