// +[FMDatabasePool databasePoolWithURL:flags:] @ 0x10023c760
// local variable allocation has failed, the output may be wrong!
id __cdecl +[FMDatabasePool databasePoolWithURL:flags:](id a1, SEL a2, id a3, int a4)
{
  __int64 v4; // x19
  id v6; // x21
  id v7; // x20
  void *v8; // x22
  void *v9; // x19

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  v7 = objc_alloc((Class)a1);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "path"));
  objc_release(v6);
  v9 = objc_msgSend(v7, "initWithPath:flags:", v8, v4);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v9);
}
