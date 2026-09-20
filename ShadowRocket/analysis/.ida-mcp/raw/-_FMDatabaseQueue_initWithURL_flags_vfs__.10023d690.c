// -[FMDatabaseQueue initWithURL:flags:vfs:] @ 0x10023d690
// local variable allocation has failed, the output may be wrong!
FMDatabaseQueue *__cdecl -[FMDatabaseQueue initWithURL:flags:vfs:](FMDatabaseQueue *self, SEL a2, id a3, int a4, id a5)
{
  __int64 v5; // x19
  id v8; // x22
  void *v9; // x20
  FMDatabaseQueue *v10; // x19

  v5 = *(_QWORD *)&a4;
  v8 = objc_retain(a5);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "path"));
  v10 = -[FMDatabaseQueue initWithPath:flags:vfs:](self, "initWithPath:flags:vfs:", v9, v5, v8);
  objc_release(v8);
  objc_release(v9);
  return v10;
}
