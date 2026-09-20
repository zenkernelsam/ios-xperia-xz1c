// +[DLWMessageChannel tunnel] @ 0x100155204 size=0x4c
id __cdecl +[DLWMessageChannel tunnel](id a1, SEL a2)
{
  id v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(+[DLWMessageContext sharedContext](&OBJC_CLASS___DLWMessageContext, "sharedContext"));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "tunnelChannel"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}