// +[FMDatabasePool databasePoolWithURL:] @ 0x10023c694
id __cdecl +[FMDatabasePool databasePoolWithURL:](id a1, SEL a2, id a3)
{
  id v4; // x20
  id v5; // x19
  void *v6; // x21
  void *v7; // x19

  v4 = objc_retain(a3);
  v5 = objc_alloc((Class)a1);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "path"));
  objc_release(v4);
  v7 = objc_msgSend(v5, "initWithPath:", v6);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v7);
}
