// -[DLWConfigReader truncate] @ 0x100106e20
void __cdecl -[DLWConfigReader truncate](DLWConfigReader *self, SEL a2)
{
  NSLock *v3; // x20
  FMDatabase *v4; // x20
  FMDatabase *v5; // x20
  FMDatabase *v6; // x20
  NSLock *v7; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader lock](self, "lock"));
  -[NSLock lock](v3, "lock");
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase open](v4, "open");
  objc_release(v4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase executeUpdate:](v5, "executeUpdate:", CFSTR("DELETE FROM config"));
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase close](v6, "close");
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader lock](self, "lock"));
  -[NSLock unlock](v7, "unlock");
  objc_release(v7);
}
