// +[FMDatabaseQueue databaseQueueWithURL:flags:] @ 0x10023d620
// local variable allocation has failed, the output may be wrong!
FMDatabaseQueue *__cdecl +[FMDatabaseQueue databaseQueueWithURL:flags:](id a1, SEL a2, id a3, int a4)
{
  __int64 v4; // x19
  void *v6; // x21
  void *v7; // x19

  v4 = *(_QWORD *)&a4;
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "path"));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "databaseQueueWithPath:flags:", v6, v4));
  objc_release(v6);
  return (FMDatabaseQueue *)objc_autoreleaseReturnValue(v7);
}
