// -[DLWConfigReader removeObjectAtId:] @ 0x100106edc
void __cdecl -[DLWConfigReader removeObjectAtId:](DLWConfigReader *self, SEL a2, signed __int64 a3)
{
  NSLock *v5; // x21
  FMDatabase *v6; // x21
  FMDatabase *v7; // x21
  NSNumber *v8; // x20
  FMDatabase *v9; // x20
  NSLock *v10; // x19

  v5 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader lock](self, "lock"));
  -[NSLock lock](v5, "lock");
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase open](v6, "open");
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInteger:](&OBJC_CLASS___NSNumber, "numberWithInteger:", a3));
  -[FMDatabase executeUpdate:](v7, "executeUpdate:", CFSTR("DELETE FROM config WHERE docid = ?"), v8);
  objc_release(v8);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase close](v9, "close");
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader lock](self, "lock"));
  -[NSLock unlock](v10, "unlock");
  objc_release(v10);
}
