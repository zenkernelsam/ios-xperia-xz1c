// +[DLWWeakProxy proxyWithTarget:] @ 0x1000a7798
id __cdecl +[DLWWeakProxy proxyWithTarget:](id a1, SEL a2, id a3)
{
  id v3; // x20
  DLWWeakProxy *v4; // x19

  v3 = objc_retain(a3);
  v4 = -[DLWWeakProxy initWithTarget:](objc_alloc(&OBJC_CLASS___DLWWeakProxy), "initWithTarget:", v3);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
