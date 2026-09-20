// -[FMDatabaseQueue initWithURL:flags:] @ 0x10023d898
// local variable allocation has failed, the output may be wrong!
FMDatabaseQueue *__cdecl -[FMDatabaseQueue initWithURL:flags:](FMDatabaseQueue *self, SEL a2, id a3, int a4)
{
  __int64 v4; // x19
  void *v6; // x21
  FMDatabaseQueue *v7; // x19

  v4 = *(_QWORD *)&a4;
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "path"));
  v7 = -[FMDatabaseQueue initWithPath:flags:vfs:](self, "initWithPath:flags:vfs:", v6, v4, 0);
  objc_release(v6);
  return v7;
}
