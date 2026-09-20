// +[FMDatabasePool databasePoolWithPath:] @ 0x10023c64c
id __cdecl +[FMDatabasePool databasePoolWithPath:](id a1, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x19

  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_alloc((Class)a1), "initWithPath:", v4);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
