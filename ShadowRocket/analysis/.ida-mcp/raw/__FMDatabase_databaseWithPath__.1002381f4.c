// +[FMDatabase databaseWithPath:] @ 0x1002381f4
FMDatabase *__cdecl +[FMDatabase databaseWithPath:](id a1, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x19

  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_alloc((Class)a1), "initWithPath:", v4);
  objc_release(v4);
  return (FMDatabase *)objc_autoreleaseReturnValue(v5);
}
