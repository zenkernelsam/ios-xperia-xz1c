// -[DLWServer parseEarlyDataPath:] @ 0x1000aa434
id __cdecl -[DLWServer parseEarlyDataPath:](DLWServer *self, SEL a2, id a3)
{
  id v3; // x24
  __CFString *v4; // x19
  __int64 v5; // x1
  void *v6; // x22
  __CFString *v7; // x20
  char *v8; // x0
  char *v9; // x21
  char *v10; // x4
  char *v11; // x0
  __int64 v12; // x1
  char *v13; // x26
  char *v14; // x23
  unsigned int v15; // w0
  char v16; // w9
  char *v18; // x25
  void *v19; // x0
  void *v20; // x20
  char *v21; // x28
  unsigned int v22; // w0
  unsigned int v23; // w24
  char *v24; // x27
  char *v25; // x0
  char *v26; // x20
  void *v27; // x27
  __int64 v28; // x28
  void *v29; // x20
  __int64 v30; // x2
  void *v31; // x20
  const __CFString *v32; // x2
  void *v34; // [xsp+0h] [xbp-70h]
  unsigned int v35; // [xsp+Ch] [xbp-64h]
  char v36; // [xsp+10h] [xbp-60h]
  __int64 v37; // [xsp+18h] [xbp-58h]

  v4 = (__CFString *)objc_retain(a3);
  v6 = (void *)objc_opt_new(&OBJC_CLASS___DLWWSEarlyData, v5);
  objc_msgSend(v6, "setName:", &stru_100735290);
  objc_msgSend(v6, "setLength:", 0);
  if ( v4 && -[__CFString length](v4, "length") )
  {
    if ( ((unsigned int)-[__CFString hasPrefix:](v4, "hasPrefix:", CFSTR("/")) & 1) == 0 )
    {
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("/"), "stringByAppendingString:", v4));
      objc_release(v4);
      v4 = v7;
    }
    v8 = (char *)-[__CFString length](v4, "length");
    if ( v8 )
    {
      v9 = v8;
      v10 = 0;
      v34 = v6;
      do
      {
        v11 = (char *)-[__CFString rangeOfString:options:range:](
                        v4,
                        "rangeOfString:options:range:",
                        CFSTR("ed="),
                        0,
                        v10,
                        v9 - v10,
                        v34);
        v13 = v11;
        if ( v11 )
        {
          if ( v11 == (char *)0x7FFFFFFFFFFFFFFFLL )
            break;
          v37 = v12;
          v14 = v11 - 1;
          v15 = (unsigned int)-[__CFString characterAtIndex:](v4, "characterAtIndex:", v11 - 1);
          v16 = v15;
          if ( v15 <= 0x3F && ((1LL << v15) & 0x8000004800000000LL) != 0 )
          {
            v35 = v15;
            v36 = v15;
            v18 = &v13[v37];
            v19 = -[__CFString rangeOfString:options:range:](
                    v4,
                    "rangeOfString:options:range:",
                    CFSTR("&"),
                    0,
                    &v13[v37],
                    v9 - &v13[v37]);
            v20 = v19;
            if ( v19 == (void *)0x7FFFFFFFFFFFFFFFLL )
              v21 = v9;
            else
              v21 = (char *)v19;
            v22 = (unsigned int)-[__CFString characterAtIndex:](v4, "characterAtIndex:", v13 - 1);
            v23 = v22;
            if ( (v22 == 63 || v22 == 35) && v20 != (void *)0x7FFFFFFFFFFFFFFFLL )
              v14 = v13;
            v24 = (char *)(v21 - v18);
            v25 = (char *)-[__CFString rangeOfString:options:range:](
                            v4,
                            "rangeOfString:options:range:",
                            CFSTR(","),
                            0,
                            v18,
                            v21 - v18);
            if ( v25 == (char *)0x7FFFFFFFFFFFFFFFLL )
            {
              v6 = v34;
            }
            else
            {
              v26 = v25;
              v27 = objc_retainAutoreleasedReturnValue(-[__CFString substringWithRange:](v4, "substringWithRange:", v25 + 1, v21 - (v25 + 1)));
              v6 = v34;
              objc_msgSend(v34, "setName:", v27);
              objc_release(v27);
              v24 = (char *)(v26 - v18);
            }
            v28 = v21 - v13;
            v29 = objc_retainAutoreleasedReturnValue(-[__CFString substringWithRange:](v4, "substringWithRange:", v18, v24));
            objc_msgSend(v6, "setLength:", (int)objc_msgSend(v29, "intValue"));
            objc_release(v29);
            if ( v23 == 35 )
              v30 = 1;
            else
              v30 = 2;
            objc_msgSend(v6, "setVia:", v30);
            v31 = objc_retainAutoreleasedReturnValue(
                    -[__CFString stringByReplacingCharactersInRange:withString:](
                      v4,
                      "stringByReplacingCharactersInRange:withString:",
                      v14,
                      v28 + 1,
                      &stru_100735290));
            objc_msgSend(v6, "setPath:", v31);
            objc_release(v31);
            v3 = objc_retain(v6);
            v16 = v36;
            v15 = v35;
          }
          if ( v15 <= 0x3F && ((1LL << v16) & 0x8000004800000000LL) != 0 )
            goto LABEL_35;
          v12 = v37;
        }
        v10 = &v13[v12];
      }
      while ( &v13[v12] < v9 );
    }
  }
  if ( -[__CFString length](v4, "length") )
    v32 = v4;
  else
    v32 = CFSTR("/");
  objc_msgSend(v6, "setPath:", v32);
  v3 = objc_retain(v6);
LABEL_35:
  objc_release(v6);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v3);
}
