// -[DLWRegexRule nsExecuteWithString:macthed:] @ 0x10010164c
id __cdecl -[DLWRegexRule nsExecuteWithString:macthed:](DLWRegexRule *self, SEL a2, id a3, bool *a4)
{
  id v6; // x19
  NSString *v7; // x23
  unsigned __int8 v8; // w22
  NSRegularExpression *v9; // x23
  NSTextCheckingResult *v10; // x22
  id v11; // x20
  NSString *v12; // x24
  NSRegularExpression *v13; // x24
  void *v14; // x25
  id v15; // x23
  unsigned __int64 v16; // x20
  void *v17; // x20
  void *v18; // x21
  _QWORD v20[4]; // [xsp+8h] [xbp-D8h] BYREF
  id v21; // [xsp+28h] [xbp-B8h]
  DLWRegexRule *v22; // [xsp+30h] [xbp-B0h]
  __int64 *v23; // [xsp+38h] [xbp-A8h]
  __int64 *v24; // [xsp+40h] [xbp-A0h]
  unsigned __int8 v25; // [xsp+48h] [xbp-98h]
  __int64 v26; // [xsp+50h] [xbp-90h] BYREF
  __int64 *v27; // [xsp+58h] [xbp-88h]
  __int64 v28; // [xsp+60h] [xbp-80h]
  __int64 (__fastcall *v29)(); // [xsp+68h] [xbp-78h]
  __int64 (__fastcall *v30)(); // [xsp+70h] [xbp-70h]
  id v31; // [xsp+78h] [xbp-68h]
  __int64 v32; // [xsp+80h] [xbp-60h] BYREF
  __int64 *v33; // [xsp+88h] [xbp-58h]
  __int64 v34; // [xsp+90h] [xbp-50h]
  __int64 v35; // [xsp+98h] [xbp-48h]

  v6 = objc_retain(a3);
  *a4 = 0;
  if ( -[DLWRegexRule isRewrite](self, "isRewrite") )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule replacement](self, "replacement"));
    if ( -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("_")) )
    {
      v8 = 1;
    }
    else
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule replacement](self, "replacement"));
      v8 = -[NSString isEqualToString:](v12, "isEqualToString:", CFSTR("-"));
      objc_release(v12);
    }
    objc_release(v7);
    v32 = 0;
    v33 = &v32;
    v34 = 0x2020000000LL;
    v35 = 0;
    v26 = 0;
    v27 = &v26;
    v28 = 0x3032000000LL;
    v29 = sub_10010192C;
    v30 = sub_10010193C;
    v31 = 0;
    v13 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule regex](self, "regex"));
    v14 = objc_msgSend(v6, "length");
    v20[0] = _NSConcreteStackBlock;
    v20[1] = 3254779904LL;
    v20[2] = sub_100101944;
    v20[3] = &unk_10071B990;
    v23 = &v26;
    v24 = &v32;
    v15 = objc_retain(v6);
    v25 = v8;
    v21 = v15;
    v22 = self;
    -[NSRegularExpression enumerateMatchesInString:options:range:usingBlock:](
      v13,
      "enumerateMatchesInString:options:range:usingBlock:",
      v15,
      0,
      0,
      v14,
      v20);
    objc_release(v13);
    if ( v33[3] )
    {
      *a4 = 1;
      -[DLWRegexRule setUrl:](self, "setUrl:", v15);
      v16 = v33[3];
      if ( v16 < (unsigned __int64)objc_msgSend(v15, "length") )
      {
        v17 = (void *)v27[5];
        v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "substringFromIndex:", v33[3]));
        objc_msgSend(v17, "appendString:", v18);
        objc_release(v18);
      }
      v11 = objc_retain((id)v27[5]);
    }
    else
    {
      v11 = 0;
    }
    objc_release(v21);
    _Block_object_dispose(&v26, 8);
    objc_release(v31);
    _Block_object_dispose(&v32, 8);
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule regex](self, "regex"));
    v10 = objc_retainAutoreleasedReturnValue(
            -[NSRegularExpression firstMatchInString:options:range:](
              v9,
              "firstMatchInString:options:range:",
              v6,
              0,
              0,
              objc_msgSend(v6, "length")));
    objc_release(v9);
    if ( v10 )
    {
      -[DLWRegexRule setUrl:](self, "setUrl:", v6);
      *a4 = 1;
    }
    objc_release(v10);
    v11 = 0;
  }
  objc_release(v6);
  return objc_autoreleaseReturnValue(v11);
}
