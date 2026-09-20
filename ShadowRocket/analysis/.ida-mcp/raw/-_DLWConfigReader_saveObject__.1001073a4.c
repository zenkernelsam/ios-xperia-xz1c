// -[DLWConfigReader saveObject:] @ 0x1001073a4
id __cdecl -[DLWConfigReader saveObject:](DLWConfigReader *self, SEL a2, id a3)
{
  id v4; // x19
  NSLock *v5; // x21
  void *v6; // x21
  FMDatabase *v7; // x22
  FMDatabase *v8; // x22
  void *v9; // x23
  void *v10; // x25
  void *v11; // x26
  void *v12; // x27
  void *v13; // x28
  void *v14; // x24
  unsigned int v15; // w21
  FMDatabase *v16; // x22
  NSNumber *v17; // x22
  NSNumber *v18; // x20
  NSDate *v19; // x21
  double v20; // d0
  double v21; // d8
  FMDatabase *v22; // x22
  void *v23; // x23
  void *v24; // x24
  void *v25; // x25
  void *v26; // x26
  void *v27; // x27
  NSNumber *v28; // x28
  FMDatabase *v29; // x23
  FMDatabase *v30; // x23
  NSLock *v31; // x20
  NSNumber *v32; // x0

  v4 = objc_retain(a3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader lock](self, "lock"));
    -[NSLock lock](v5, "lock");
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("id")));
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
    -[FMDatabase open](v7, "open");
    objc_release(v7);
    if ( v6 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("section")));
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("name")));
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("value")));
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("option")));
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("ext")));
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("id")));
      v15 = -[FMDatabase executeUpdate:](
              v8,
              "executeUpdate:",
              CFSTR("UPDATE config SET section = ?, name = ?, value = ?, option = ?, ext = ? WHERE docid = ?"),
              v9,
              v10,
              v11,
              v12,
              v13,
              v14);
      objc_release(v14);
      objc_release(v13);
      objc_release(v12);
      objc_release(v11);
      objc_release(v10);
      objc_release(v9);
      objc_release(v8);
      v16 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
      -[FMDatabase close](v16, "close");
      objc_release(v16);
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("id")));
    }
    else
    {
      v19 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
      -[NSDate timeIntervalSince1970](v19, "timeIntervalSince1970");
      v21 = v20;
      objc_release(v19);
      v22 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
      v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("section")));
      v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("name")));
      v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("value")));
      v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("option")));
      v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("ext")));
      v28 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithDouble:](&OBJC_CLASS___NSNumber, "numberWithDouble:", v21));
      v15 = -[FMDatabase executeUpdate:](
              v22,
              "executeUpdate:",
              CFSTR("INSERT INTO config(section, name, value, option, ext, created)VALUES(?,?,?,?,?,?)"),
              v23,
              v24,
              v25,
              v26,
              v27,
              v28);
      objc_release(v28);
      objc_release(v27);
      objc_release(v26);
      objc_release(v25);
      objc_release(v24);
      objc_release(v23);
      objc_release(v22);
      v29 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
      v17 = objc_retainAutoreleasedReturnValue(
              +[NSNumber numberWithLongLong:](
                &OBJC_CLASS___NSNumber,
                "numberWithLongLong:",
                -[FMDatabase lastInsertRowId](v29, "lastInsertRowId")));
      objc_release(v29);
      v30 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
      -[FMDatabase close](v30, "close");
      objc_release(v30);
    }
    v31 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader lock](self, "lock"));
    -[NSLock unlock](v31, "unlock");
    objc_release(v31);
    if ( v15 )
      v32 = v17;
    else
      v32 = 0;
    v18 = objc_retain(v32);
    objc_release(v17);
  }
  else
  {
    v18 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v18);
}
