// -[DLWServer parsePluginParam:] @ 0x10005f95c
id __cdecl -[DLWServer parsePluginParam:](DLWServer *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 v5; // x0
  NSString *v6; // x20
  void *v7; // x21
  id v8; // x20
  NSNumber *v9; // x21
  __int64 v10; // x0
  __int64 v11; // x0
  NSString *v12; // x23
  void *v13; // x24
  NSNumber *v14; // x22
  const __CFString *v15; // x3
  void *v16; // x0
  NSNumber *v17; // x2
  void *v18; // x0
  NSString *v20; // x22
  unsigned int v21; // w23
  NSNumber *v22; // x0
  void *v23; // x24
  __int64 v24; // x1
  void *v25; // x23
  id v26; // x24
  void *v27; // x0
  void *v28; // x25
  __int64 v29; // x28
  void *i; // x21
  void *v31; // x26
  NSCharacterSet *v32; // x27
  void *v33; // x26
  NSNumber *v34; // [xsp+8h] [xbp-128h]
  __int128 v35; // [xsp+10h] [xbp-120h] BYREF
  __int128 v36; // [xsp+20h] [xbp-110h]
  __int128 v37; // [xsp+30h] [xbp-100h]
  __int128 v38; // [xsp+40h] [xbp-F0h]
  _BYTE v39[128]; // [xsp+50h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v4, v5) & 1) == 0 )
  {
    v10 = objc_opt_class(&OBJC_CLASS___NSString);
    if ( (objc_opt_isKindOfClass(v4, v10) & 1) != 0 && objc_msgSend(v4, "length") )
    {
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "dataUsingEncoding:", 4));
      v8 = objc_retainAutoreleasedReturnValue(
             +[NSJSONSerialization JSONObjectWithData:options:error:](
               &OBJC_CLASS___NSJSONSerialization,
               "JSONObjectWithData:options:error:",
               v9,
               1,
               0));
      v11 = objc_opt_class(&OBJC_CLASS___NSDictionary);
      if ( (objc_opt_isKindOfClass(v8, v11) & 1) != 0 )
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
        if ( -[NSString isEqualToString:](v12, "isEqualToString:", CFSTR("kcptun")) )
        {
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("nocomp")));
          objc_release(v13);
          objc_release(v12);
          if ( !v13 )
          {
            v14 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
            v15 = CFSTR("nocomp");
            v16 = v8;
            v17 = v14;
            goto LABEL_32;
          }
        }
        else
        {
          objc_release(v12);
        }
        v20 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
        v21 = -[NSString isEqualToString:](v20, "isEqualToString:", CFSTR("cloak"));
        objc_release(v20);
        if ( !v21 )
          goto LABEL_34;
        v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("alternativeNames")));
        v14 = v22;
        if ( v22 && (unsigned int)-[NSNumber containsString:](v22, "containsString:", CFSTR(",")) )
        {
          v34 = v9;
          v23 = objc_retainAutoreleasedReturnValue(-[NSNumber componentsSeparatedByString:](v14, "componentsSeparatedByString:", CFSTR(",")));
          v25 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v24);
          v35 = 0u;
          v36 = 0u;
          v37 = 0u;
          v38 = 0u;
          v26 = objc_retain(v23);
          v27 = objc_msgSend(v26, "countByEnumeratingWithState:objects:count:", &v35, v39, 16);
          if ( v27 )
          {
            v28 = v27;
            v29 = *(_QWORD *)v36;
            do
            {
              for ( i = 0; i != v28; i = (char *)i + 1 )
              {
                if ( *(_QWORD *)v36 != v29 )
                  objc_enumerationMutation(v26);
                v31 = *(void **)(*((_QWORD *)&v35 + 1) + 8LL * (_QWORD)i);
                v32 = objc_retainAutoreleasedReturnValue(
                        +[NSCharacterSet whitespaceAndNewlineCharacterSet](
                          &OBJC_CLASS___NSCharacterSet,
                          "whitespaceAndNewlineCharacterSet"));
                v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v31, "stringByTrimmingCharactersInSet:", v32));
                objc_release(v32);
                if ( objc_msgSend(v33, "length") )
                  objc_msgSend(v25, "addObject:", v33);
                objc_release(v33);
              }
              v28 = objc_msgSend(v26, "countByEnumeratingWithState:objects:count:", &v35, v39, 16);
            }
            while ( v28 );
          }
          objc_release(v26);
          objc_msgSend(v8, "setObject:forKeyedSubscript:", v25, CFSTR("alternativeNames"));
          objc_release(v25);
          objc_release(v26);
          v9 = v34;
          goto LABEL_33;
        }
        v17 = (NSNumber *)__NSArray0__;
        v15 = CFSTR("alternativeNames");
        v16 = v8;
LABEL_32:
        objc_msgSend(v16, "setObject:forKeyedSubscript:", v17, v15);
LABEL_33:
        objc_release(v14);
        goto LABEL_34;
      }
      objc_release(v8);
      objc_release(v9);
    }
    v18 = (void *)__NSDictionary0__;
    goto LABEL_15;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  if ( -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("kcptun")) )
  {
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("nocomp")));
    objc_release(v7);
    objc_release(v6);
    if ( !v7 )
    {
      v8 = objc_msgSend(v4, "mutableCopy");
      v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
      objc_msgSend(v8, "setObject:forKeyedSubscript:", v9, CFSTR("nocomp"));
LABEL_34:
      objc_release(v9);
      goto LABEL_16;
    }
  }
  else
  {
    objc_release(v6);
  }
  v18 = v4;
LABEL_15:
  v8 = objc_retain(v18);
LABEL_16:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}
