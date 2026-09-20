// +[DLWHTTP2Header headerWithName:value:] @ 0x1000eb9c8
id __cdecl +[DLWHTTP2Header headerWithName:value:](id a1, SEL a2, id a3, id a4)
{
  id v5; // x21
  id v6; // x19
  DLWHTTP2Header *v7; // x20

  v5 = objc_retain(a4);
  v6 = objc_retain(a3);
  v7 = objc_alloc_init(&OBJC_CLASS___DLWHTTP2Header);
  -[DLWHTTP2Header setName:](v7, "setName:", v6);
  objc_release(v6);
  -[DLWHTTP2Header setValue:](v7, "setValue:", v5);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v7);
}
