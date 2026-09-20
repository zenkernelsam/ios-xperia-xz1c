// -[DLWConfigReader replacePolicy:withPolicy:] @ 0x1001078e0
int __cdecl -[DLWConfigReader replacePolicy:withPolicy:](DLWConfigReader *self, SEL a2, id a3, id a4)
{
  id v6; // x21
  id v7; // x20
  NSLock *v8; // x22
  FMDatabase *v9; // x22
  FMDatabase *v10; // x22
  unsigned int v11; // w23
  FMDatabase *v12; // x21
  int v13; // w20
  FMDatabase *v14; // x21
  NSLock *v15; // x19

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader lock](self, "lock"));
  -[NSLock lock](v8, "lock");
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase open](v9, "open");
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  v11 = -[FMDatabase executeUpdate:](
          v10,
          "executeUpdate:",
          CFSTR("UPDATE config SET option=? WHERE option MATCH(?)"),
          v6,
          v7);
  objc_release(v6);
  objc_release(v7);
  objc_release(v10);
  if ( v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
    v13 = -[FMDatabase changes](v12, "changes");
    objc_release(v12);
  }
  else
  {
    v13 = 0;
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase close](v14, "close");
  objc_release(v14);
  v15 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader lock](self, "lock"));
  -[NSLock unlock](v15, "unlock");
  objc_release(v15);
  return v13;
}
