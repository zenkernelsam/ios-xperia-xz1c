// -[FMDatabasePool inDatabase:] @ 0x10023d1b8
void __cdecl -[FMDatabasePool inDatabase:](FMDatabasePool *self, SEL a2, id a3)
{
  void (__fastcall **v4)(id, id); // x20
  id v5; // x21

  v4 = (void (__fastcall **)(id, id))objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[FMDatabasePool db](self, "db"));
  v4[2](v4, v5);
  objc_release(v4);
  -[FMDatabasePool pushDatabaseBackInPool:](self, "pushDatabaseBackInPool:", v5);
  objc_release(v5);
}
