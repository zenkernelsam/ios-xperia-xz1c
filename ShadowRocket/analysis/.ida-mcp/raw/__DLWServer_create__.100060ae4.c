// +[DLWServer create:] @ 0x100060ae4
id __cdecl +[DLWServer create:](id a1, SEL a2, id a3)
{
  id v3; // x20
  DLWServer *v4; // x19

  v3 = objc_retain(a3);
  v4 = -[DLWServer initWithDictionary:](objc_alloc(&OBJC_CLASS___DLWServer), "initWithDictionary:", v3);
  objc_release(v3);
  -[DLWServer save](v4, "save");
  return objc_autoreleaseReturnValue(v4);
}
