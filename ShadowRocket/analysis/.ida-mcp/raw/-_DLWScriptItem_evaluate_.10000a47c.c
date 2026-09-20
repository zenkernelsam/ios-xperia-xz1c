// -[DLWScriptItem evaluate] @ 0x10000a47c
id __cdecl -[DLWScriptItem evaluate](DLWScriptItem *self, SEL a2)
{
  id v3; // x21
  DLWScriptMessage *v4; // x20
  id v5; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem name](self, "name"));
  v4 = objc_retainAutoreleasedReturnValue(+[DLWScriptMessage messageWithName:](&OBJC_CLASS___DLWScriptMessage, "messageWithName:", v3));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem evaluateWithRequest:done:](self, "evaluateWithRequest:done:", v4, &stru_100718658));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
