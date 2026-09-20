// +[DLWScriptItem fromDictionary:] @ 0x100004ea0
id __cdecl +[DLWScriptItem fromDictionary:](id a1, SEL a2, id a3)
{
  id v3; // x20
  DLWScriptItem *v4; // x19

  v3 = objc_retain(a3);
  v4 = -[DLWScriptItem initWithDictionary:](objc_alloc(&OBJC_CLASS___DLWScriptItem), "initWithDictionary:", v3);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
