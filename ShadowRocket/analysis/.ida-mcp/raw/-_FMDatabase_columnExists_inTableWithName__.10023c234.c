// -[FMDatabase columnExists:inTableWithName:] @ 0x10023c234
bool __cdecl -[FMDatabase columnExists:inTableWithName:](FMDatabase *self, SEL a2, id a3, id a4)
{
  id v6; // x22
  void *v7; // x19
  void *v8; // x20
  id v9; // x22
  unsigned int v10; // w21
  void *v11; // x24
  void *v12; // x25
  unsigned int v13; // w26

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(a4, "lowercaseString"));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "lowercaseString"));
  objc_release(v6);
  v9 = objc_retainAutoreleasedReturnValue(-[FMDatabase getTableSchema:](self, "getTableSchema:", v7));
  do
  {
    v10 = (unsigned int)objc_msgSend(v9, "next");
    if ( !v10 )
      break;
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "stringForColumn:", CFSTR("name")));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "lowercaseString"));
    v13 = (unsigned int)objc_msgSend(v12, "isEqualToString:", v8);
    objc_release(v12);
    objc_release(v11);
  }
  while ( !v13 );
  objc_msgSend(v9, "close");
  objc_release(v9);
  objc_release(v7);
  objc_release(v8);
  return v10;
}
