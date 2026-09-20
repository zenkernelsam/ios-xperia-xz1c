// +[FMDatabaseQueue databaseQueueWithURL:] @ 0x10023d574
FMDatabaseQueue *__cdecl +[FMDatabaseQueue databaseQueueWithURL:](id a1, SEL a2, id a3)
{
  void *v4; // x20
  void *v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "path"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "databaseQueueWithPath:", v4));
  objc_release(v4);
  return (FMDatabaseQueue *)objc_autoreleaseReturnValue(v5);
}
