// +[FMDatabaseQueue databaseQueueWithPath:] @ 0x10023d52c
FMDatabaseQueue *__cdecl +[FMDatabaseQueue databaseQueueWithPath:](id a1, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x19

  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_alloc((Class)a1), "initWithPath:", v4);
  objc_release(v4);
  return (FMDatabaseQueue *)objc_autoreleaseReturnValue(v5);
}
