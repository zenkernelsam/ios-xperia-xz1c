// -[DLWConfigReader executeQuery:] @ 0x100105f28
id __cdecl -[DLWConfigReader executeQuery:](DLWConfigReader *self, SEL a2, id a3)
{
  id v4; // x20
  FMDatabase *v5; // x19
  __int64 v6; // x1
  FMDatabase *v7; // x19
  void *v8; // x20
  id v9; // x22
  NSString *v10; // x19
  void *v11; // x19
  NSNumber *v12; // x26
  NSNumber *v13; // x28
  void *v14; // x19
  void *v15; // x21
  void *v16; // x27
  void *v17; // x20
  void *v18; // x23
  NSNumber *v19; // x8
  NSDictionary *v20; // x25
  FMDatabase *v21; // x19
  void *v22; // x19
  DLWConfigReader *v24; // [xsp+0h] [xbp-130h]
  id v25; // [xsp+8h] [xbp-128h]
  NSNumber *v26; // [xsp+10h] [xbp-120h]
  NSString *v27; // [xsp+18h] [xbp-118h]
  id v28; // [xsp+20h] [xbp-110h]
  void *v29; // [xsp+28h] [xbp-108h]
  __CFString *v30; // [xsp+30h] [xbp-100h]
  _QWORD v31[9]; // [xsp+40h] [xbp-F0h] BYREF
  _QWORD v32[9]; // [xsp+88h] [xbp-A8h] BYREF
  char v33; // [xsp+140h] [xbp+10h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase open](v5, "open");
  objc_release(v5);
  v29 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  v25 = v4;
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("SELECT docid, * FROM config "), "stringByAppendingString:", v4));
  v9 = objc_retainAutoreleasedReturnValue(-[FMDatabase executeQuery:withVAList:](v7, "executeQuery:withVAList:", v8, &v33));
  objc_release(v8);
  objc_release(v7);
  v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "columnNameToIndexMap"));
  v24 = self;
  v10 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader path](self, "path"));
  v27 = objc_retainAutoreleasedReturnValue(-[NSString lastPathComponent](v10, "lastPathComponent"));
  objc_release(v10);
  if ( (unsigned int)objc_msgSend(v9, "next") )
  {
    do
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "objectForKeyedSubscript:", CFSTR("remarks")));
      if ( v11 )
        v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "safeStringForColumn:", CFSTR("remarks")));
      else
        v30 = &stru_100735290;
      objc_release(v11);
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForColumnIndex:", objc_msgSend(v9, "columnIndexForName:", CFSTR("created"))));
      v31[0] = CFSTR("id");
      v13 = objc_retainAutoreleasedReturnValue(
              +[NSNumber numberWithInt:](
                &OBJC_CLASS___NSNumber,
                "numberWithInt:",
                objc_msgSend(v9, "intForColumn:", CFSTR("docid"))));
      v32[0] = v13;
      v31[1] = CFSTR("section");
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "safeStringForColumn:"));
      v32[1] = v14;
      v31[2] = CFSTR("name");
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "safeStringForColumn:"));
      v32[2] = v15;
      v31[3] = CFSTR("value");
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "safeStringForColumn:"));
      v32[3] = v16;
      v31[4] = CFSTR("option");
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "safeStringForColumn:"));
      v32[4] = v17;
      v31[5] = CFSTR("ext");
      v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "safeStringForColumn:"));
      v32[5] = v18;
      v31[6] = CFSTR("created");
      v19 = v12;
      if ( !v12 )
      {
        v26 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
        v19 = v26;
      }
      v32[6] = v19;
      v32[7] = v30;
      v31[7] = CFSTR("remarks");
      v31[8] = CFSTR("filename");
      v32[8] = v27;
      v20 = objc_retainAutoreleasedReturnValue(
              +[NSDictionary dictionaryWithObjects:forKeys:count:](
                &OBJC_CLASS___NSDictionary,
                "dictionaryWithObjects:forKeys:count:",
                v32,
                v31,
                9));
      objc_msgSend(v29, "addObject:", v20);
      objc_release(v20);
      if ( !v12 )
        objc_release(v26);
      objc_release(v18);
      objc_release(v17);
      objc_release(v16);
      objc_release(v15);
      objc_release(v14);
      objc_release(v13);
      objc_release(v12);
      objc_release(v30);
    }
    while ( ((unsigned int)objc_msgSend(v9, "next") & 1) != 0 );
  }
  objc_msgSend(v9, "close");
  v21 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](v24, "db"));
  -[FMDatabase close](v21, "close");
  objc_release(v21);
  v22 = objc_msgSend(v29, "copy");
  objc_release(v27);
  objc_release(v28);
  objc_release(v9);
  objc_release(v29);
  objc_release(v25);
  return objc_autoreleaseReturnValue(v22);
}
