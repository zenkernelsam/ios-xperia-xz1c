// -[DLWScriptItem evaluateWithRequest:done:] @ 0x100009e68
id __cdecl -[DLWScriptItem evaluateWithRequest:done:](DLWScriptItem *self, SEL a2, id a3, id a4)
{
  id v6; // x22
  id v7; // x19
  id v8; // x21
  id v9; // x20

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
  v9 = objc_retainAutoreleasedReturnValue(
         -[DLWScriptItem evaluateWithQueue:request:response:done:](
           self,
           "evaluateWithQueue:request:response:done:",
           v8,
           v7,
           0,
           v6));
  objc_release(v6);
  objc_release(v7);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v9);
}
