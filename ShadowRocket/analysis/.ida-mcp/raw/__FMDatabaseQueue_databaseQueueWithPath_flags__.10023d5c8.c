// +[FMDatabaseQueue databaseQueueWithPath:flags:] @ 0x10023d5c8
// local variable allocation has failed, the output may be wrong!
FMDatabaseQueue *__cdecl +[FMDatabaseQueue databaseQueueWithPath:flags:](id a1, SEL a2, id a3, int a4)
{
  __int64 v4; // x19
  id v6; // x21
  void *v7; // x19

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  v7 = objc_msgSend(objc_alloc((Class)a1), "initWithPath:flags:", v6, v4);
  objc_release(v6);
  return (FMDatabaseQueue *)objc_autoreleaseReturnValue(v7);
}
