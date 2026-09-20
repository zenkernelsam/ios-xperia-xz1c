// -[DLWLoggingReader executeQuery:] @ 0x1001b3944
id __cdecl -[DLWLoggingReader executeQuery:](DLWLoggingReader *self, SEL a2, id a3)
{
  id v4; // x21
  NSString *v5; // x19
  FMDatabase *v6; // x20
  void *v7; // x19
  id v8; // x21
  void *v9; // x24
  __int64 v10; // x1
  void *v11; // x25
  NSArray *v12; // x26
  void *v13; // x0
  void *v14; // x27
  __int64 v15; // x22
  void *i; // x23
  __int64 v17; // x28
  void *v18; // x19
  void *v19; // x20
  void *v20; // x19
  NSArray *v21; // x25
  FMDatabase *v23; // [xsp+0h] [xbp-190h]
  id v24; // [xsp+8h] [xbp-188h]
  NSMutableArray *v25; // [xsp+10h] [xbp-180h]
  NSArray *v26; // [xsp+18h] [xbp-178h]
  __int128 v27; // [xsp+20h] [xbp-170h] BYREF
  __int128 v28; // [xsp+30h] [xbp-160h]
  __int128 v29; // [xsp+40h] [xbp-150h]
  __int128 v30; // [xsp+50h] [xbp-140h]
  char *v31; // [xsp+60h] [xbp-130h]
  _BYTE v32[128]; // [xsp+68h] [xbp-128h] BYREF
  _QWORD v33[9]; // [xsp+E8h] [xbp-A8h] BYREF
  char v34; // [xsp+1A0h] [xbp+10h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLoggingReader path](self, "path"));
  v6 = objc_retainAutoreleasedReturnValue(+[FMDatabase databaseWithPath:](&OBJC_CLASS___FMDatabase, "databaseWithPath:", v5));
  objc_release(v5);
  if ( -[FMDatabase open](v6, "open") )
  {
    v31 = &v34;
    v24 = v4;
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("SELECT docid AS id, * FROM logging "), "stringByAppendingString:", v4));
    v23 = v6;
    v8 = objc_retainAutoreleasedReturnValue(-[FMDatabase executeQuery:withVAList:](v6, "executeQuery:withVAList:", v7, &v34));
    objc_release(v7);
    v33[0] = CFSTR("id");
    v33[1] = CFSTR("host");
    v33[2] = CFSTR("type");
    v33[3] = CFSTR("url");
    v33[4] = CFSTR("ua");
    v33[5] = CFSTR("result");
    v33[6] = CFSTR("server");
    v33[7] = CFSTR("elapsed");
    v33[8] = CFSTR("created");
    v26 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v33, 9));
    v25 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 20));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "columnNameToIndexMap"));
    if ( (unsigned int)objc_msgSend(v8, "next") )
    {
      do
      {
        v11 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v10);
        v27 = 0u;
        v28 = 0u;
        v29 = 0u;
        v30 = 0u;
        v12 = objc_retain(v26);
        v13 = -[NSArray countByEnumeratingWithState:objects:count:](
                v12,
                "countByEnumeratingWithState:objects:count:",
                &v27,
                v32,
                16);
        if ( v13 )
        {
          v14 = v13;
          v15 = *(_QWORD *)v28;
          do
          {
            for ( i = 0; i != v14; i = (char *)i + 1 )
            {
              if ( *(_QWORD *)v28 != v15 )
                objc_enumerationMutation(v12);
              v17 = *(_QWORD *)(*((_QWORD *)&v27 + 1) + 8LL * (_QWORD)i);
              v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKeyedSubscript:", v17));
              objc_release(v18);
              if ( v18 )
              {
                v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKeyedSubscript:", v17));
                v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForColumnIndex:", objc_msgSend(v19, "intValue")));
                objc_release(v19);
                if ( v20 )
                  objc_msgSend(v11, "setObject:forKeyedSubscript:", v20, v17);
                objc_release(v20);
              }
            }
            v14 = -[NSArray countByEnumeratingWithState:objects:count:](
                    v12,
                    "countByEnumeratingWithState:objects:count:",
                    &v27,
                    v32,
                    16);
          }
          while ( v14 );
        }
        objc_release(v12);
        -[NSMutableArray addObject:](v25, "addObject:", v11);
        objc_release(v11);
      }
      while ( ((unsigned int)objc_msgSend(v8, "next") & 1) != 0 );
    }
    objc_msgSend(v8, "close");
    -[FMDatabase close](v23, "close");
    objc_release(v23);
    v21 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithArray:](&OBJC_CLASS___NSArray, "arrayWithArray:", v25));
    objc_release(v9);
    objc_release(v25);
    objc_release(v26);
    objc_release(v8);
    v4 = v24;
  }
  else
  {
    v21 = (NSArray *)objc_retain(__NSArray0__);
    objc_release(v6);
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v21);
}
