// -[DLWScriptItem evaluateWithDone:] @ 0x10000a5b4
id __cdecl -[DLWScriptItem evaluateWithDone:](DLWScriptItem *self, SEL a2, id a3)
{
  id v4; // x21
  id v5; // x22
  DLWScriptMessage *v6; // x20
  id v7; // x19

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem name](self, "name"));
  v6 = objc_retainAutoreleasedReturnValue(+[DLWScriptMessage messageWithName:](&OBJC_CLASS___DLWScriptMessage, "messageWithName:", v5));
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem evaluateWithRequest:done:](self, "evaluateWithRequest:done:", v6, v4));
  objc_release(v4);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v7);
}
