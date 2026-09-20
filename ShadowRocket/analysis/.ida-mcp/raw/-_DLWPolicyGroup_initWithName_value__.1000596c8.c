// -[DLWPolicyGroup initWithName:value:] @ 0x1000596c8
DLWPolicyGroup *__cdecl -[DLWPolicyGroup initWithName:value:](DLWPolicyGroup *self, SEL a2, id a3, id a4)
{
  id v6; // x21
  id v7; // x19
  __int64 v8; // x1
  DLWPolicyGroup *v9; // x20
  __int64 v10; // x1
  void *v11; // x24
  void *v12; // x19
  void *v13; // x21
  unsigned __int64 v14; // x25
  void *v15; // x27
  void *v16; // x19
  void *v17; // x28
  char *v18; // x0
  void *v19; // x19
  char *v20; // x21
  void *v21; // x21
  void *v22; // x23
  void *v23; // x22
  NSArray *items; // x0
  id v26; // [xsp+0h] [xbp-70h]
  id v27; // [xsp+8h] [xbp-68h]
  NSArray *v28; // [xsp+10h] [xbp-60h]
  void *v29; // [xsp+18h] [xbp-58h]

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v9 = -[DLWPolicyGroup init](self, "init");
  if ( v9 )
  {
    v27 = v6;
    v28 = (NSArray *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v8);
    v29 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v10);
    v26 = v7;
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "componentsSeparatedByString:", CFSTR(",")));
    -[DLWPolicyGroup setType:](v9, "setType:", CFSTR("select"));
    if ( objc_msgSend(v11, "count") )
    {
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "objectAtIndexedSubscript:", 0));
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "lowercaseString"));
      -[DLWPolicyGroup setType:](v9, "setType:", v13);
      objc_release(v13);
      objc_release(v12);
      if ( (unsigned __int64)objc_msgSend(v11, "count") >= 2 )
      {
        v14 = 1;
        do
        {
          v15 = objc_autoreleasePoolPush();
          v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "objectAtIndexedSubscript:", v14));
          v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "dlw_stripSpace"));
          objc_release(v16);
          v18 = (char *)objc_msgSend(v17, "rangeOfString:", CFSTR("="));
          if ( v18 == (char *)0x7FFFFFFFFFFFFFFFLL )
          {
            v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "uppercaseString"));
            -[NSArray addObject:](v28, "addObject:", v19);
          }
          else
          {
            v20 = v18;
            v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "substringToIndex:", v18));
            v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "substringFromIndex:", v20 + 1));
            v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "dlw_stripSpace"));
            v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "dlw_stripSpace"));
            objc_msgSend(v29, "setObject:forKeyedSubscript:", v22, v23);
            objc_release(v23);
            objc_release(v22);
            objc_release(v21);
          }
          objc_release(v19);
          objc_release(v17);
          objc_autoreleasePoolPop(v15);
          ++v14;
        }
        while ( v14 < (unsigned __int64)objc_msgSend(v11, "count") );
      }
    }
    v6 = v27;
    -[DLWPolicyGroup setName:](v9, "setName:", v27);
    items = v9->items;
    v9->items = v28;
    objc_release(items);
    -[DLWPolicyGroup setParameters:](v9, "setParameters:", v29);
    objc_release(v11);
    objc_release(v29);
    v7 = v26;
  }
  objc_release(v7);
  objc_release(v6);
  return v9;
}
