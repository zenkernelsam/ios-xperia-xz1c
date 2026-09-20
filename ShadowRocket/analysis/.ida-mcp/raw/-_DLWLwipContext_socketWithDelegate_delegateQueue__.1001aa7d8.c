// -[DLWLwipContext socketWithDelegate:delegateQueue:] @ 0x1001aa7d8 size=0x78
id __cdecl -[DLWLwipContext socketWithDelegate:delegateQueue:](DLWLwipContext *self, SEL a2, id a3, id a4)
{
  id v6; // x22
  id v7; // x19
  DLWLwipSocket *v8; // x20

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = -[DLWLwipSocket initWithContext:delegate:delegateQueue:](
         objc_alloc(&OBJC_CLASS___DLWLwipSocket),
         "initWithContext:delegate:delegateQueue:",
         self,
         v7,
         v6);
  objc_release(v6);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v8);
}