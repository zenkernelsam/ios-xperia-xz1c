// +[DLWScriptMessage messageWithName:] @ 0x1001ad028
DLWScriptMessage *__cdecl +[DLWScriptMessage messageWithName:](id a1, SEL a2, id a3)
{
  id v4; // x20
  id v5; // x19

  v4 = objc_retain(a3);
  v5 = objc_alloc_init((Class)a1);
  objc_msgSend(v5, "setName:", v4);
  objc_release(v4);
  return (DLWScriptMessage *)objc_autoreleaseReturnValue(v5);
}
