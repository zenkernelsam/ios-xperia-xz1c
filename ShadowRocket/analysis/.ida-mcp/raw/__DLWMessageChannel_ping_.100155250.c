// +[DLWMessageChannel ping] @ 0x100155250
id __cdecl +[DLWMessageChannel ping](id a1, SEL a2)
{
  id v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(+[DLWMessageContext sharedContext](&OBJC_CLASS___DLWMessageContext, "sharedContext"));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "pingChannel"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
