// -[DLWDNSTunnel resolveLocal:type:callbackQueue:block:] @ 0x1000e0270 size=0xc4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDNSTunnel resolveLocal:type:callbackQueue:block:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        int a4,
        id a5,
        id a6)
{
  __int64 v8; // x20
  id v10; // x19
  id v11; // x21
  id v12; // x23
  void *v13; // x24

  v8 = *(_QWORD *)&a4;
  v10 = objc_retain(a3);
  v11 = objc_retain(a5);
  v12 = objc_retain(a6);
  if ( ((unsigned int)objc_msgSend(v10, "containsString:", CFSTR(".")) & 1) == 0 )
  {
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "stringByAppendingString:", CFSTR(".local")));
    objc_release(v10);
    v10 = v13;
  }
  -[DLWDNSTunnel syslibResolve:type:callbackQueue:block:](
    self,
    "syslibResolve:type:callbackQueue:block:",
    v10,
    v8,
    v11,
    v12);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
}