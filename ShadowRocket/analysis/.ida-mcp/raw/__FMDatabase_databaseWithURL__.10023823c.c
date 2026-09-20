// +[FMDatabase databaseWithURL:] @ 0x10023823c
FMDatabase *__cdecl +[FMDatabase databaseWithURL:](id a1, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x19

  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_alloc((Class)a1), "initWithURL:", v4);
  objc_release(v4);
  return (FMDatabase *)objc_autoreleaseReturnValue(v5);
}
