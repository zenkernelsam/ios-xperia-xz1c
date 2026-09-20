// +[DLWDNSMessage messageWithDomain:] @ 0x1001b09ec
id __cdecl +[DLWDNSMessage messageWithDomain:](id a1, SEL a2, id a3)
{
  id v3; // x20
  __int64 v4; // x1
  void *v5; // x19

  v3 = objc_retain(a3);
  v5 = (void *)objc_opt_new(&OBJC_CLASS___DLWDNSMessage, v4);
  objc_msgSend(v5, "setDomain:", v3);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
