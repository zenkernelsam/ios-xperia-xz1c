// -[FMDatabasePool initWithURL:flags:vfs:] @ 0x10023c7dc
// local variable allocation has failed, the output may be wrong!
FMDatabasePool *__cdecl -[FMDatabasePool initWithURL:flags:vfs:](FMDatabasePool *self, SEL a2, id a3, int a4, id a5)
{
  __int64 v5; // x19
  id v8; // x22
  void *v9; // x20
  FMDatabasePool *v10; // x19

  v5 = *(_QWORD *)&a4;
  v8 = objc_retain(a5);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "path"));
  v10 = -[FMDatabasePool initWithPath:flags:vfs:](self, "initWithPath:flags:vfs:", v9, v5, v8);
  objc_release(v8);
  objc_release(v9);
  return v10;
}
